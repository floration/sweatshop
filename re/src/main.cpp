// re - a PS1 / late-90s survival-horror style rendering engine and scene maker.
// Window, input, the main loop, the room window, and the --shots self test. See DESIGN.md for the architecture.
#define NOMINMAX
#include "editor.h"
#include <shellapi.h>

static FILE* g_log = 0;
void logf_(const char* fmt, ...) { char b[1024]; va_list a; va_start(a, fmt); vsnprintf(b, sizeof b, fmt, a); va_end(a); if (g_log) { fprintf(g_log, "%s\n", b); fflush(g_log); } OutputDebugStringA(b); OutputDebugStringA("\n"); }
void fatal(const char* fmt, ...) { char b[1024]; va_list a; va_start(a, fmt); vsnprintf(b, sizeof b, fmt, a); va_end(a); LOG("FATAL %s", b); MessageBoxA(0, b, "re", MB_ICONERROR); exit(1); }

static Engine g_E; static Game g_G; static Editor g_Ed; static Presenter g_P; static Canvas g_cv, g_rcv;
static int g_mode = 0, g_rawX = 0, g_rawY = 0; static bool g_quitOnEsc = false, g_running = true; static HWND g_hwnd, g_room;

static LRESULT CALLBACK wndProc(HWND h, UINT m, WPARAM w, LPARAM l) {
    switch (m) {
    case WM_KEYDOWN: case WM_SYSKEYDOWN: if (!(l & (1 << 30))) g_in.hit[w & 255] = true; g_in.down[w & 255] = true; if (w == VK_F10 || w == VK_MENU) return 0; break;
    case WM_KEYUP: case WM_SYSKEYUP: g_in.down[w & 255] = false; if (w == VK_F10 || w == VK_MENU) return 0; break;
    case WM_CHAR: if (w >= 32 && w < 127) g_in.chars += (char)w; return 0;
    case WM_SYSCHAR: return 0;
    case WM_KILLFOCUS: memset(g_in.down, 0, sizeof g_in.down); g_in.lb = g_in.rb = g_in.mb = false; break;
    case WM_LBUTTONDOWN: g_in.lb = g_in.lbHit = true; SetCapture(h); return 0;
    case WM_LBUTTONUP: g_in.lb = false; g_in.lbUp = true; ReleaseCapture(); return 0;
    case WM_RBUTTONDOWN: g_in.rb = g_in.rbHit = true; SetCapture(h); return 0;
    case WM_RBUTTONUP: g_in.rb = false; ReleaseCapture(); return 0;
    case WM_MBUTTONDOWN: g_in.mb = true; SetCapture(h); return 0;
    case WM_MBUTTONUP: g_in.mb = false; ReleaseCapture(); return 0;
    case WM_MOUSEMOVE: g_rawX = (short)LOWORD(l); g_rawY = (short)HIWORD(l); return 0;
    case WM_MOUSEWHEEL: g_in.wheel += GET_WHEEL_DELTA_WPARAM(w) / 120; return 0;
    case WM_SIZE: g_P.dirty = true; return 0;
    case WM_DROPFILES: { char f[MAX_PATH]; if (DragQueryFileA((HDROP)w, 0, f, MAX_PATH)) { Scene n; if (n.load(f)) { if (g_Ed.dirty) g_Ed.save(); g_E.sc = n; g_E.rebuild(); g_E.loadBgs(); g_Ed.plans.clear(); g_Ed.opened(); g_mode = 0; g_Ed.say(std::string("opened ") + f); } else g_Ed.say("not a scene: " + n.err); } DragFinish((HDROP)w); return 0; }
    case WM_CLOSE: if (g_Ed.dirty) g_Ed.save(); g_running = false; DestroyWindow(h); return 0;
    case WM_DESTROY: PostQuitMessage(0); return 0;
    }
    return DefWindowProcA(h, m, w, l);
}
// the room window: mouse orbits the view, keys go to the editor
static LRESULT CALLBACK roomProc(HWND h, UINT m, WPARAM w, LPARAM l) {
    switch (m) {
    case WM_KEYDOWN: case WM_KEYUP: case WM_CHAR: case WM_SYSKEYDOWN: case WM_SYSKEYUP: return wndProc(g_hwnd, m, w, l);
    case WM_LBUTTONDOWN: g_rin.lb = g_rin.lbHit = true; SetCapture(h); return 0;
    case WM_LBUTTONUP: g_rin.lb = false; ReleaseCapture(); return 0;
    case WM_MOUSEMOVE: g_rin.mx = (short)LOWORD(l); g_rin.my = (short)HIWORD(l); return 0;
    case WM_MOUSEWHEEL: g_rin.wheel += GET_WHEEL_DELTA_WPARAM(w) / 120; return 0;
    case WM_CLOSE: g_Ed.roomWin = false; g_Ed.roomWinClosedByUser = true; ShowWindow(h, SW_HIDE); return 0;
    case WM_ERASEBKGND: return 1;
    }
    return DefWindowProcA(h, m, w, l);
}
static void blitGdi(HWND hw, const Canvas& cv) {
    std::vector<u32> bgr(cv.px.size()); for (size_t i = 0; i < bgr.size(); i++) { u32 c = cv.px[i]; bgr[i] = (c & 0xff) << 16 | (c & 0xff00) | (c >> 16 & 0xff); }
    BITMAPINFO bi = {}; bi.bmiHeader.biSize = sizeof bi.bmiHeader; bi.bmiHeader.biWidth = cv.w; bi.bmiHeader.biHeight = -cv.h; bi.bmiHeader.biPlanes = 1; bi.bmiHeader.biBitCount = 32;
    HDC dc = GetDC(hw); StretchDIBits(dc, 0, 0, cv.w, cv.h, 0, 0, cv.w, cv.h, bgr.data(), &bi, DIB_RGB_COLORS, SRCCOPY); ReleaseDC(hw, dc);
}

static void startPlay(int f, P2 at, float yaw) { P2 p = g_E.sc.nearestWalkable(f, at); g_G.E = &g_E; g_G.start(f, p, yaw); g_mode = 1; }

// ---- headless self test: bakes every camera and renders frames into test_results\ ----
static void runShots() {
    CreateDirectoryA("test_results", 0); Scene& sc = g_E.sc; g_sfx.mute = true;   // the tests never make a sound
    { g_models.scan(); int ok = 0; for (auto& f : g_models.files) { const Model* m = g_models.get(f); if (m->ok) ok++; LOG("model %-34s %s %.2f x %.2f x %.2f m, %d tris", f.c_str(), m->ok ? "ok" : m->err.c_str(), m->mx.x - m->mn.x, m->mx.z - m->mn.z, m->mx.y, (int)m->tris.size()); }
      LOG("models: %d of %d loaded from models\\, %d distinct images", ok, (int)g_models.files.size(), (int)g_models.images.size());
      int props = 0, miss = 0; for (auto& b : sc.boxes) if (!b.model.empty()) { props++; const Model* m = g_models.get(b.model); if (!m || !m->ok) miss++; } LOG("scene props: %d (%d missing)", props, miss);
      // inspection bakes: the same scene under flat bright light, close cameras on the props
      Scene lit; lit.parse(sc.text()); lit.ambient = V(.7f, .7f, .7f); lit.rehash(); lit.build();
      struct Q { const char* n; vec3 p, t; float fov; } qs[] = { { "desk", V(17.8f, 1.7f, -1.2f), V(17.8f, .8f, -3.1f), 55 }, { "corr", V(18.5f, 1.6f, 3.0f), V(21.2f, .5f, 3.1f), 55 },
          { "store", V(3.8f, 1.9f, 10.4f), V(2.4f, 1.0f, 7.4f), 60 }, { "wall", V(14, 1.5f, 3.6f), V(14, 1.4f, 2.0f), 60 },
          { "desk1", V(17.6f, 1.55f, -0.6f), V(16.4f, .6f, -2.7f), 58 }, { "desk1_side", V(14.8f, 1.3f, -1.6f), V(16.5f, .55f, -2.6f), 60 } };
      for (auto& q : qs) { Cam c; c.pos = q.p; c.tgt = q.t; c.fov = q.fov; Background bg = bakeCamera(lit, c); char fn[128]; snprintf(fn, sizeof fn, "test_results/props_lit_%s.png", q.n); writePng(fn, bg.c888.data(), psx::SW, psx::SH, 2); } }
    LOG("scene %s: %d floors, %d rooms, %d doors/windows, %d faces, %d cameras, %d lights", sc.path.c_str(), (int)sc.floors.size(), (int)sc.rooms.size(), (int)sc.openings.size(), (int)sc.faces.size(), (int)sc.cams.size(), (int)sc.lights.size());
    // the text format must survive a round trip
    { std::string t1 = sc.text(); Scene c2; c2.parse(t1); std::string t2 = c2.text(); LOG("round trip: %s (%d chars)", t1 == t2 ? "identical" : "DIFFERENT", (int)t1.size());
      int bad = 0; for (size_t i = 0; i < sc.boxes.size() && i < c2.boxes.size(); i++) if (fabsf(sc.boxes[i].y - c2.boxes[i].y) > .01f || fabsf(sc.boxes[i].yaw - c2.boxes[i].yaw) > .01f) bad++;
      for (size_t i = 0; i < sc.rooms.size() && i < c2.rooms.size(); i++) if (len(sc.rooms[i].ccol - c2.rooms[i].ccol) > .01f || fabsf(sc.rooms[i].h - c2.rooms[i].h) > .01f) bad++;
      LOG("round trip values: %s", bad ? "MISMATCH" : "boxes and rooms preserved"); FILE* f = fopen("test_results/export.txt", "wb"); if (f) { fwrite(t1.data(), 1, t1.size(), f); fclose(f); } }
    for (size_t i = 0; i < sc.cams.size(); i++) { DWORD t0 = GetTickCount(); Background bg = bakeCamera(sc, sc.cams[i]); saveBackground(bg, bgPath(sc, sc.cams[i])); LOG("baked %s in %u ms", sc.cams[i].name.c_str(), (unsigned)(GetTickCount() - t0)); }
    g_E.loadBgs(); g_G.E = &g_E; Canvas cv; char fn[256];
    for (size_t i = 0; i < sc.cams.size(); i++) {
        const Cam& c = sc.cams[i]; P2 at; int fl = c.floor; float e = sc.elev(fl);
        if (!c.zone.empty()) at = centroid(c.zone);
        else { vec3 d = norm(c.tgt - c.pos); float t = d.y < -.05f ? -(c.pos.y - e) / d.y : 4; at = P(c.pos.x + d.x * t, c.pos.z + d.z * t); }
        at = sc.nearestWalkable(fl, at);
        for (int k = 0; k < 64; k++) {   // nudge until the camera can actually see the test figure
            P2 q = k ? sc.nearestWalkable(fl, P(at.x + cosf(k * 2.4f) * (.3f + k * .05f), at.z + sinf(k * 2.4f) * (.3f + k * .05f))) : at; vec3 ch = V(q.x, e + 1.2f, q.z), d = ch - c.pos; float dl = len(d);
            psx::Gte gg = g_E.camGte((int)i); float px, py, pz; if (!sc.bvh.occluded(c.pos, d * (1 / dl), dl - .3f) && gg.project(ch, px, py, pz) && px > 40 && px < 280 && py > 40 && py < 200) { at = q; break; }
        }
        g_G.start(fl, at, atan2f(c.pos.x - at.x, -(c.pos.z - at.z)) + .6f); g_G.cam = (int)i; g_G.camLocked = true; g_G.update(1 / 30.0f); g_G.help = false;
        g_G.render(cv); snprintf(fn, sizeof fn, "test_results/play_%s.png", c.name.c_str()); writePng(fn, cv.px.data(), cv.w, cv.h, 2);
        if (c.name == "office" || c.name == "corrE" || c.name == "store") { g_G.realtime = true; g_G.render(cv); snprintf(fn, sizeof fn, "test_results/props_live_%s.png", c.name.c_str()); writePng(fn, cv.px.data(), cv.w, cv.h, 2); g_G.realtime = false; }
        if (i == 0) {
            g_G.realtime = true; g_G.render(cv); writePng("test_results/realtime.png", cv.px.data(), cv.w, cv.h, 2); g_G.realtime = false;
            g_G.showMask = true; g_G.render(cv); writePng("test_results/mask.png", cv.px.data(), cv.w, cv.h, 2); g_G.showMask = false;
            psx::Settings keep = psx::S; psx::S.affine = false; psx::S.snap = false; psx::S.dither = false; psx::S.rgb555 = false; psx::S.otSort = false; psx::S.maskMode = 2;
            g_G.realtime = true; g_G.render(cv); writePng("test_results/realtime_modern.png", cv.px.data(), cv.w, cv.h, 2); g_G.realtime = false; psx::S = keep;
            g_G.help = true; g_G.render(cv); writePng("test_results/help.png", cv.px.data(), cv.w, cv.h, 2); g_G.help = false;
            g_G.showVram = true; g_G.render(cv); writePng("test_results/vram.png", cv.px.data(), cv.w, cv.h, 1); g_G.showVram = false;
        }
    }
    // walk test: from the spawn, hold forward for 4 seconds, turning a little
    startPlay(sc.spawnFloor, sc.spawn, sc.spawnYaw); g_G.zs.clear(); g_G.camLocked = false; g_G.cam = g_G.pickCamera(-1); int camsSeen = 1, lastCam = g_G.cam;
    for (int f = 0; f < 240; f++) { memset(g_in.hit, 0, sizeof g_in.hit); g_in.down[VK_UP] = true; g_in.down[VK_SHIFT] = f > 60; g_in.down[VK_RIGHT] = (f / 40) % 3 == 1; g_G.update(1 / 30.0f); if (g_G.cam != lastCam) { camsSeen++; lastCam = g_G.cam; LOG("walk: frame %d camera -> %s at %.2f %.2f", f, sc.cams[g_G.cam].name.c_str(), g_G.pos.x, g_G.pos.z); } }
    memset(g_in.down, 0, sizeof g_in.down); g_G.render(cv); writePng("test_results/walk_end.png", cv.px.data(), cv.w, cv.h, 2);
    LOG("walk: ended at %.2f %.2f after %d camera(s)", g_G.pos.x, g_G.pos.z, camsSeen);
    // fire test
    g_in.down[VK_SPACE] = true; g_in.hit['F'] = true; g_G.update(1 / 30.0f); g_in.hit['F'] = false; g_G.update(1 / 30.0f); g_G.render(cv); writePng("test_results/fire.png", cv.px.data(), cv.w, cv.h, 2); memset(g_in.down, 0, sizeof g_in.down);
    // door tests: walk into a door, and into the linked stairwell door
    auto doorTest = [&](const char* tag, int fl, P2 at, float yaw) {
        startPlay(fl, at, yaw); g_G.zs.clear(); g_G.camLocked = false; g_G.cam = g_G.pickCamera(-1); int f0 = g_G.floor; bool shot = false; int f = 0;
        for (; f < 200; f++) { memset(g_in.hit, 0, sizeof g_in.hit); g_in.down[VK_UP] = g_G.doorPhase == 0 && f < 60; g_in.hit['E'] = g_G.doorPhase == 0 && f > 20 && f % 5 == 0; g_G.update(1 / 30.0f);
            if (g_G.doorPhase == 2 && g_G.doorT > 1.1f && !shot) { shot = true; g_G.render(cv); snprintf(fn, sizeof fn, "test_results/door_%s.png", tag); writePng(fn, cv.px.data(), cv.w, cv.h, 2); }
            if (shot && g_G.doorPhase == 0) break; }
        memset(g_in.down, 0, sizeof g_in.down); for (int k = 0; k < 3; k++) g_G.update(1 / 30.0f); g_G.render(cv); snprintf(fn, sizeof fn, "test_results/door_%s_after.png", tag); writePng(fn, cv.px.data(), cv.w, cv.h, 2);
        LOG("door %s: %s, floor %d -> %d, now at %.2f %.2f %.2f, camera %s", tag, shot ? "went through" : "DID NOT OPEN", f0, g_G.floor, g_G.pos.x, g_G.pos.y, g_G.pos.z, sc.cams.empty() ? "-" : sc.cams[g_G.cam].name.c_str());
    };
    doorTest("hall", 0, P(9.2f, 3.1f), PI / 2); doorTest("stairs", 0, P(21.2f, 3.0f), PI / 2);
    // flashlight: the same spot with it on and off, over the baked background and in real time
    { memset(g_in.down, 0, sizeof g_in.down); memset(g_in.hit, 0, sizeof g_in.hit); startPlay(0, P(6.2f, 5.0f), -PI / 2 - .35f); g_G.zs.clear(); g_G.camLocked = false; g_G.update(1 / 30.0f);
      g_G.torch = false; g_G.render(cv); writePng("test_results/flashlight_off.png", cv.px.data(), cv.w, cv.h, 2);
      g_G.torch = true; LARGE_INTEGER q0, q1, qf; QueryPerformanceFrequency(&qf); QueryPerformanceCounter(&q0); g_G.render(cv); QueryPerformanceCounter(&q1); writePng("test_results/flashlight_on.png", cv.px.data(), cv.w, cv.h, 2);
      LOG("flashlight: %d lit polygons, frame %.1f ms", g_E.flashLit, (q1.QuadPart - q0.QuadPart) * 1000.0 / qf.QuadPart);
      // shining it straight at the fixed camera: the lens flares
      { float cfOff = g_G.camFlash; vec3 cp = g_E.sc.cams[g_G.cam].pos; g_G.yaw = atan2f(cp.x - g_G.pos.x, -(cp.z - g_G.pos.z)); g_G.anim = A_AIM; g_G.render(cv); writePng("test_results/flashlight_cam.png", cv.px.data(), cv.w, cv.h, 2);
        float cfAt = g_G.camFlash; g_G.yaw += .9f; g_G.render(cv); writePng("test_results/flashlight_cam_side.png", cv.px.data(), cv.w, cv.h, 2);
        LOG("flashlight: lens flare %.2f pointed away, %.2f at the camera, %.2f turned 50 deg off", cfOff, cfAt, g_G.camFlash); g_G.anim = A_IDLE; }
      g_G.realtime = true; g_G.render(cv); writePng("test_results/flashlight_realtime.png", cv.px.data(), cv.w, cv.h, 2); g_G.realtime = false;
      startPlay(0, P(12.0f, 3.0f), PI / 2); g_G.zs.clear(); g_G.update(1 / 30.0f); g_G.render(cv); writePng("test_results/flashlight_corridor.png", cv.px.data(), cv.w, cv.h, 2); }
    // the yard: run up the mud corridor toward the tower. It sweeps, locks its laser on, sounds the siren, fires.
    { int yf = -1; for (size_t i = 0; i < sc.floors.size(); i++) if (sc.floors[i].name == "yard") yf = (int)i;
      if (yf >= 0) {
        auto step = [&](int n) { for (int k = 0; k < n; k++) { g_G.update(1 / 30.0f); memset(g_in.hit, 0, sizeof g_in.hit); } };
        auto shotPng = [&](const char* n) { g_G.render(cv); snprintf(fn, sizeof fn, "test_results/%s.png", n); writePng(fn, cv.px.data(), cv.w, cv.h, 2); };
        memset(g_in.down, 0, sizeof g_in.down); startPlay(yf, P(42.5f, -3), 0); g_G.zs.clear(); g_G.camLocked = false; g_G.help = false;
        LOG("yard: %d sentries, start at %.1f %.1f (cam %s), in the open: %d", (int)g_G.sentries.size(), g_G.pos.x, g_G.pos.z, g_G.cam >= 0 ? sc.cams[g_G.cam].name.c_str() : "-", (int)g_G.inSky());
        step(45); shotPng("yard_start");
        { int in = 0, n = 0; float zmin = 1e9f, zmax = -1e9f; for (int f = 0; f < 240; f++) { g_G.update(1 / 30.0f); auto& s = g_G.sentries[0]; if (s.st != 0) continue; n++; zmin = tmin(zmin, s.spotTgt.z); zmax = tmax(zmax, s.spotTgt.z); if (s.spotTgt.z < -13.5f && s.spotTgt.z > -28.5f) in++; }
          LOG("yard: sweeping, the light's target sat in yardB %d of %d frames (z %.1f .. %.1f)", in, n, zmin, zmax); }
        if (!g_G.sentries.empty()) {
            const Light& tl = sc.lights[g_G.sentries[0].li]; int lastSt = 0; bool scanPic = false, aimPic = false; int sirenF = -1, f = 0; g_in.down[VK_UP] = true; g_in.down[VK_SHIFT] = true;
            for (; f < 1500 && g_G.deadT < 0; f++) { step(1); auto& s = g_G.sentries[0]; float d = len(V(g_G.pos.x - tl.p.x, 0, g_G.pos.z - tl.p.z));
                if (s.st != lastSt) { LOG("yard: sentry state %d -> %d at %.1f m from the tower (z %.1f)", lastSt, s.st, d, g_G.pos.z); lastSt = s.st; if (s.st == 2) sirenF = f; }
                if (!scanPic && g_G.pos.z < -30 && s.st == 0) { scanPic = true; g_in.down[VK_SHIFT] = false; shotPng("yard_scan"); }
                if (!aimPic && s.st == 1 && s.stT > .4f) { aimPic = true; shotPng("yard_aim"); }
                if (sirenF >= 0 && f == sirenF + 8) shotPng("yard_siren"); }
            g_in.down[VK_UP] = g_in.down[VK_SHIFT] = false;
            LOG("yard: %s after %.1f s at z %.1f (cause %d)", g_G.deadT >= 0 ? "shot dead" : "STILL ALIVE", f / 30.0f, g_G.pos.z, g_G.deathCause);
            step(3); shotPng("yard_shot"); step(20); shotPng("death_slowmo"); step(100); shotPng("death_fade");
            step(30); shotPng("death_screen"); step(45); shotPng("death_title"); step(60); shotPng("death_title2");
            g_G.corpsePool = 1.25f; step(2); shotPng("death_pool_full");   /* the pool at its widest: every limb lying in it must still show */
            LOG("yard: death screen %.1f s in, pool %.2f m", g_G.deathR, g_G.corpsePool);
            g_in.hit[VK_RETURN] = true; step(1); LOG("yard: try again -> floor %d at %.1f %.1f, hp %d", g_G.floor, g_G.pos.x, g_G.pos.z, g_G.hp);
            // the view of the tower from the low camera, with the beam sweeping
            startPlay(yf, P(42.5f, -31), 0); g_G.zs.clear(); step(50); shotPng("yard_tower");
            // first person with the laser on you: looking straight into it, then looking off to the side
            startPlay(yf, P(42.3f, -40), 0); g_G.zs.clear(); step(30); LOG("yard: at z -40 the sentry is in state %d", g_G.sentries[0].st); shotPng("yard_cone"); step(40); shotPng("yard_cone_on");
            startPlay(yf, P(41.2f, -22), 0); g_G.zs.clear(); step(30); shotPng("yard_cone_B");
            g_in.hit['Q'] = true; step(1); { int w = 0; while (g_G.fpPhase != 4 && g_G.fpPhase != 3 && w < 3000) { step(1); Sleep(2); w++; } } step(20); shotPng("fp_laser_into");
            LOG("yard: fp laser shot taken (phase %d)", g_G.fpPhase);
            g_in.hit['Q'] = true; step(40);
            // the yardD camera: the beam's cone is gone, only its pool of light on the mud
            startPlay(yf, P(42.5f, -58), PI); g_G.zs.clear(); step(10); shotPng("yard_D_spot");
        } } }
    // window glass in the flashlight: the office window, from the room camera and in first person, torch off then on
    { auto step = [&](int n) { for (int k = 0; k < n; k++) { g_G.update(1 / 30.0f); memset(g_in.hit, 0, sizeof g_in.hit); } };
      auto shotPng = [&](const char* n) { g_G.render(cv); snprintf(fn, sizeof fn, "test_results/%s.png", n); writePng(fn, cv.px.data(), cv.w, cv.h, 2); };
      memset(g_in.down, 0, sizeof g_in.down); startPlay(0, P(20.6f, -2.2f), 1.05f); g_G.zs.clear(); g_G.torch = false; step(5); shotPng("glass_off");
      g_G.torch = true; step(3); shotPng("glass_torch"); LOG("glass: %d pane(s) lit by the torch from the room camera", g_E.glassLit);
      g_in.hit['Q'] = true; step(1); { int w = 0; while (g_G.fpPhase != 4 && g_G.fpPhase != 3 && w < 3000) { step(1); Sleep(2); w++; } } step(25); g_G.torch = true; step(2); shotPng("glass_fp_torch");
      LOG("glass: first person, torch %d, %d pane(s) lit", (int)g_G.torch, g_E.glassLit); g_in.hit['Q'] = true; step(40); g_G.torch = false; }
    // zombie: it notices you at the spawn and shambles over; aim (locks on) and shoot it down
    if (!sc.enemies.empty()) {
        auto step = [&](int n) { for (int k = 0; k < n; k++) { g_G.update(1 / 30.0f); memset(g_in.hit, 0, sizeof g_in.hit); } };
        auto shotPng = [&](const char* n) { g_G.render(cv); snprintf(fn, sizeof fn, "test_results/%s.png", n); writePng(fn, cv.px.data(), cv.w, cv.h, 2); };
        // the four kinds side by side on a black stage, then each face close up
        { Engine& e = g_E; LOG("zombies: %d enemies in the scene, kinds %s %s %s %s", (int)sc.enemies.size(), ZK_NAMES[0], ZK_NAMES[1], ZK_NAMES[2], ZK_NAMES[3]);
          auto stage = [&](vec3 eye, vec3 tgt, float fov, int only, const char* n) { e.orbitFloor = 0; e.noWorld = true; e.stageLight = true; e.orbitG.setCamera(eye, tgt, fov);
              for (int k = 0; k < ZK_COUNT; k++) if (only < 0 || only == k) e.extras.push_back({ zombiePose(Z_IDLE, 1.2f, k * 1.3f), V(only < 0 ? -1.65f + k * 1.1f : 0, 0, 0), only < 0 ? 0 : -.35f, k });
              e.frame(Engine::ORBIT_CAM, false, false, zombiePose(Z_IDLE, 0, 0), V(0, 0, 0), 0, 0, nullptr, 0, 0, V(0, 0, 0)); e.noWorld = false; e.stageLight = false;
              cv.resize(psx::SW, psx::SH); e.gpu.display(cv.px.data()); snprintf(fn, sizeof fn, "test_results/%s.png", n); writePng(fn, cv.px.data(), cv.w, cv.h, 2); };
          { std::vector<u32> sh(256 * 512); for (int k = 0; k < ZK_COUNT; k++) for (int i = 0; i < 256 * 128 && i < (int)g_zSheet[k].size(); i++) { vec3 c = g_zSheet[k][i]; sh[(size_t)k * 256 * 128 + i] = RGBc((int)(c.x * 255), (int)(c.y * 255), (int)(c.z * 255)); }
            writePng("test_results/zombie_sheets.png", sh.data(), 256, 512, 3); }   // the four texture sheets, as built (before the 256-colour CLUT)
          stage(V(0, 1.2f, -4.4f), V(0, .95f, 0), 44, -1, "zombie_lineup");
          { e.orbitFloor = 0; e.noWorld = true; e.stageLight = true; e.orbitG.setCamera(V(-1.2f, 1.3f, -2.6f), V(0, .9f, 0), 44);   // the player, on the same stage
            e.frame(Engine::ORBIT_CAM, false, true, zombiePose(Z_IDLE, 0, 0), V(0, 0, 0), 0, 0, nullptr, 0, 0, V(0, 0, 0)); e.noWorld = false; e.stageLight = false;
            cv.resize(psx::SW, psx::SH); e.gpu.display(cv.px.data()); writePng("test_results/player_stage.png", cv.px.data(), cv.w, cv.h, 2); }
          // joints bent hard (mid-stride run): the parts overlap at every joint and each end is capped, so no gaps open
          for (int v = 0; v < 2; v++) { e.orbitFloor = 0; e.noWorld = true; e.stageLight = true; e.orbitG.setCamera(v ? V(.9f, 1.0f, -1.6f) : V(-1.8f, 1.0f, -.2f), V(0, .85f, 0), 46);
            e.frame(Engine::ORBIT_CAM, false, true, e.chr.anims.sample(A_RUN, .22f), V(0, 0, 0), 0, 0, nullptr, 0, 0, V(0, 0, 0)); e.noWorld = false; e.stageLight = false;
            cv.resize(psx::SW, psx::SH); e.gpu.display(cv.px.data()); writePng(v ? "test_results/joints_run_front.png" : "test_results/joints_run_side.png", cv.px.data(), cv.w, cv.h, 2); }
          // aiming the Colt: side, front three-quarter, top, and a close-up of the hands on the gun
          { /* the aim pose solver: the barrel level and straight ahead, the left palm wrapped round the left of the grip */
            auto cost = [&]() { mat3 R[B_COUNT]; vec3 P[B_COUNT]; e.chr.skeleton(e.chr.anims.sample(A_AIM, .1f), V(0, 0, 0), 0, R, P); vec3 bar = mvec(R[B_GUN], V(0, -1, 0));
                vec3 hl = P[B_HAND_L] + mvec(R[B_HAND_L], V(0, -.05f, 0)); vec3 tg = P[B_GUN] + mvec(R[B_GUN], V(-.035f, 0, -.05f)); vec3 lpalm = mvec(R[B_HAND_L], V(0, 0, 1));
                return fabsf(bar.x) * 2 + fabsf(bar.y) + len(hl - tg) * 4 + fabsf(lpalm.y) * .3f; };
            float* A = Anims::AIM; int pr[7] = { 4, 5, 6, 7, 8, 9, 10 };
            for (float st = .2f; st > .002f; st *= .5f) for (int it = 0; it < 40; it++) { bool better = false;
                for (int q : pr) for (float d : { st, -st }) { float c0 = cost(), o = A[q]; A[q] = o + d; e.chr.anims.build(); if (cost() < c0 - 1e-6f) better = true; else { A[q] = o; e.chr.anims.build(); } } if (!better) break; }
            LOG("aim solver: %.3f { %.3f, %.3f, %.3f, %.3f, %.3f, %.3f, %.3f, %.3f, %.3f, %.3f, %.3f }", cost(), A[0], A[1], A[2], A[3], A[4], A[5], A[6], A[7], A[8], A[9], A[10]); }
          { mat3 R[B_COUNT]; vec3 P[B_COUNT]; e.chr.skeleton(e.chr.anims.sample(A_AIM, .1f), V(0, 0, 0), 0, R, P); vec3 hr = P[B_HAND_R] + mvec(R[B_HAND_R], V(0, -.05f, 0)), hl = P[B_HAND_L] + mvec(R[B_HAND_L], V(0, -.05f, 0)), mz = P[B_GUN] + mvec(R[B_GUN], e.chr.gunMuzzle);
            vec3 up = mvec(R[B_GUN], V(1, 0, 0)), bar = mvec(R[B_GUN], V(0, -1, 0));
            LOG("aim: right palm %.2f %.2f %.2f, left palm %.2f %.2f %.2f (%.1f cm apart), grip %.2f %.2f %.2f, muzzle %.2f %.2f %.2f, barrel dir %.2f %.2f %.2f, slide up %.2f %.2f %.2f, head %.2f %.2f %.2f",
                hr.x, hr.y, hr.z, hl.x, hl.y, hl.z, len(hr - hl) * 100, P[B_GUN].x, P[B_GUN].y, P[B_GUN].z, mz.x, mz.y, mz.z, bar.x, bar.y, bar.z, up.x, up.y, up.z, P[B_HEAD].x, P[B_HEAD].y, P[B_HEAD].z); }
          { const char* nm[4] = { "test_results/aim_side.png", "test_results/aim_front.png", "test_results/aim_top.png", "test_results/aim_hands.png" };
            vec3 eye[4] = { V(-2.0f, 1.35f, -.35f), V(1.1f, 1.5f, -1.9f), V(.15f, 3.0f, -.45f), V(-.55f, 1.55f, -.95f) }, at[4] = { V(0, 1.15f, -.3f), V(0, 1.2f, -.2f), V(0, 1.2f, -.4f), V(0, 1.38f, -.45f) };
            for (int v = 0; v < 4; v++) { e.orbitFloor = 0; e.noWorld = true; e.stageLight = true; e.orbitG.setCamera(eye[v], at[v], v == 3 ? 30 : 46);
              e.frame(Engine::ORBIT_CAM, false, true, e.chr.anims.sample(A_AIM, .1f), V(0, 0, 0), 0, 0, nullptr, 0, 0, V(0, 0, 0)); e.noWorld = false; e.stageLight = false;
              cv.resize(psx::SW, psx::SH); e.gpu.display(cv.px.data()); writePng(nm[v], cv.px.data(), cv.w, cv.h, 2); } }
          for (int k = 0; k < ZK_COUNT; k++) { char nm[64]; snprintf(nm, sizeof nm, "zombie_face_%s", ZK_NAMES[k]); stage(V(-.25f, 1.6f, -1.15f), V(.05f, 1.45f, 0), 40, k, nm); }
          // the crawler: posed in each state, from the front, three-quarters and close on the skull and chest
          auto cstage = [&](vec3 eye, vec3 tgt, float fov, int st, float t, float gait, const char* n) { e.orbitFloor = 0; e.noWorld = true; e.stageLight = true; e.orbitG.setCamera(eye, tgt, fov);
              e.extras.push_back({ zombiePose(Z_IDLE, 0, 0), V(0, 0, 0), 0, ZK_CRAWLER, st, t, 1.3f, gait });
              e.frame(Engine::ORBIT_CAM, false, false, zombiePose(Z_IDLE, 0, 0), V(0, 0, 0), 0, 0, nullptr, 0, 0, V(0, 0, 0)); e.noWorld = false; e.stageLight = false;
              cv.resize(psx::SW, psx::SH); e.gpu.display(cv.px.data()); snprintf(fn, sizeof fn, "test_results/%s.png", n); writePng(fn, cv.px.data(), cv.w, cv.h, 2); };
          cstage(V(0, 1.3f, -3.6f), V(0, .6f, 0), 50, Z_IDLE, 1, 0, "crawler_front");
          cstage(V(-2.6f, 1.6f, -2.6f), V(0, .55f, 0), 50, Z_WALK, 2, .3f, "crawler_walk");
          cstage(V(-.5f, 1.25f, -1.5f), V(0, 1.05f, 0), 42, Z_IDLE, 1, 0, "crawler_skull");
          cstage(V(1.8f, 1.2f, -2.8f), V(0, .8f, 0), 52, Z_ATTACK, .4f, 0, "crawler_attack_rear");
          cstage(V(1.8f, 1.2f, -2.8f), V(0, .6f, 0), 52, Z_ATTACK, .62f, 0, "crawler_attack_strike");
          cstage(V(-2.2f, 1.8f, -2.2f), V(0, .3f, 0), 50, Z_DEAD, 2, 0, "crawler_dead");
          // the eyes' trails: it lunges and swings its skull over a few frames; then dying, the eyes go out
          for (int pass = 0; pass < 2; pass++) for (int f = 0; f < 9; f++) { Sleep(20); e.orbitFloor = 0; e.noWorld = true; e.stageLight = true; e.orbitG.setCamera(V(.4f, 1.2f, -2.6f), V(0, .8f, 0), 46);
              if (pass == 0) e.extras.push_back({ zombiePose(Z_IDLE, 0, 0), V(-.6f + f * .12f, 0, 0), -.6f + f * .15f, ZK_CRAWLER, Z_ATTACK, .3f + f * .04f, 7.7f, 0 });
              else e.extras.push_back({ zombiePose(Z_IDLE, 0, 0), V(.25f, 0, 0), .3f, ZK_CRAWLER, Z_DEAD, f * .2f, 7.7f, 0 });
              e.frame(Engine::ORBIT_CAM, false, false, zombiePose(Z_IDLE, 0, 0), V(0, 0, 0), 0, 0, nullptr, 0, 0, V(0, 0, 0)); e.noWorld = false; e.stageLight = false;
              if (f == 8 || (pass == 1 && f == 3)) { cv.resize(psx::SW, psx::SH); e.gpu.display(cv.px.data()); snprintf(fn, sizeof fn, "test_results/crawler_eyes_%s.png", pass == 0 ? "trail" : f == 3 ? "dying" : "out"); writePng(fn, cv.px.data(), cv.w, cv.h, 2); } }
          // the bone worm: reared up, slithering, spitting, dead
          auto wstage = [&](vec3 eye, vec3 tgt, float fov, int st, float t, float gait, const char* n) { e.orbitFloor = 0; e.noWorld = true; e.stageLight = true; e.orbitG.setCamera(eye, tgt, fov);
              e.extras.push_back({ zombiePose(Z_IDLE, 0, 0), V(0, 0, 0), 0, ZK_WORM, st, t, 1.3f, gait });
              e.frame(Engine::ORBIT_CAM, false, false, zombiePose(Z_IDLE, 0, 0), V(0, 0, 0), 0, 0, nullptr, 0, 0, V(0, 0, 0)); e.noWorld = false; e.stageLight = false;
              cv.resize(psx::SW, psx::SH); e.gpu.display(cv.px.data()); snprintf(fn, sizeof fn, "test_results/%s.png", n); writePng(fn, cv.px.data(), cv.w, cv.h, 2); };
          wstage(V(-2.2f, 1.6f, -3.4f), V(0, .7f, .8f), 55, Z_IDLE, 1, 0, "worm_front");
          wstage(V(-4.2f, 1.4f, .6f), V(0, .6f, 1.0f), 55, Z_IDLE, 1, 0, "worm_side");
          wstage(V(-2.6f, 3.2f, -1.6f), V(0, .3f, 1.2f), 55, Z_WALK, 2, .3f, "worm_walk_a");
          wstage(V(-2.6f, 3.2f, -1.6f), V(0, .3f, 1.2f), 55, Z_WALK, 2.3f, .55f, "worm_walk_b");
          wstage(V(-.9f, 1.5f, -2.2f), V(0, 1.1f, -.2f), 42, Z_IDLE, 1, 0, "worm_skull");
          wstage(V(2.0f, 1.4f, -2.8f), V(0, .9f, .5f), 55, Z_ATTACK, .3f, 0, "worm_attack_rear");
          wstage(V(2.0f, 1.4f, -2.8f), V(0, .9f, .5f), 55, Z_ATTACK, .7f, 0, "worm_attack_spit");
          wstage(V(-2.6f, 2.4f, -2.2f), V(0, .2f, 1.0f), 55, Z_DEAD, 2, 0, "worm_dead");
          { float hy = 0; for (int st : { Z_IDLE, Z_WALK, Z_ATTACK }) for (float tt = 0; tt < 3; tt += .1f) { Worm::Spine S = Worm::spine(V(0, 0, 0), 0, st, tt, 1.3f, tt * .7f); hy = tmax(hy, S.headP.y); }
            { Worm::Spine a = Worm::spine(V(0, 0, 0), 0, Z_DEAD, 1.5f, 1.3f, .4f), b = Worm::spine(V(0, 0, 0), 0, Z_DEAD, 9.0f, 1.3f, .4f); float mv = len(a.headP - b.headP); for (int i = 0; i < Worm::N; i++) mv = tmax(mv, len(a.p[i] - b.p[i]));
              LOG("worm: dead body moved %.4f m between 1.5 s and 9 s after death (%s)", mv, mv < 1e-4f ? "lies still" : "STILL MOVING"); }
            vec3 m = Worm::mouth(V(0, 0, 0), 0, Z_IDLE, 1, 1.3f, 0); LOG("worm: skull up to %.2f m, mouth at %.2f m high %.2f m ahead (%s)", hy, m.y, -m.z, hy > .8f && hy < 2.2f ? "ok" : "BAD"); } }
        // the crawler hunting you down the yard
        { int yf = -1; for (size_t i = 0; i < sc.floors.size(); i++) if (sc.floors[i].name == "yard") yf = (int)i; int ci = -1; for (size_t i = 0; i < sc.enemies.size(); i++) if (sc.enemies[i].kind == "crawler") ci = (int)i;
          if (yf >= 0 && ci >= 0) { auto stepc = [&](int n) { for (int k = 0; k < n; k++) { g_G.update(1 / 30.0f); memset(g_in.hit, 0, sizeof g_in.hit); } };
            memset(g_in.down, 0, sizeof g_in.down); startPlay(yf, P(42.5f, -13), PI); int zi = -1; for (size_t i = 0; i < g_G.zs.size(); i++) if (g_G.zs[i].look == ZK_CRAWLER) zi = (int)i;
            if (zi >= 0) { auto& C = g_G.zs[zi]; float d0 = len(C.pos - g_G.pos); int f = 0, hp0 = g_G.hp; bool pic = false;
              for (; f < 240 && g_G.hp == hp0; f++) { stepc(1); if (!pic && C.st == Z_WALK && len(C.pos - g_G.pos) < 5) { pic = true; g_G.render(cv); writePng("test_results/crawler_yard.png", cv.px.data(), cv.w, cv.h, 2); } }
              LOG("crawler: started %.1f m away, %s after %.1f s (state %d), you at %d hp", d0, g_G.hp < hp0 ? "hit you" : "never reached you", f / 30.0f, C.st, g_G.hp); }
            // pulled into yardA: it comes right up past the fixed camera there; nothing may spike off to the sky
            startPlay(yf, P(44.0f, -1.2f), PI); g_G.zs.clear(); { Game::Zombie z; z.floor = yf; z.seed = .4f; z.look = ZK_CRAWLER; z.pos = V(43.5f, g_G.pos.y, -9); z.hp = 9; z.aware = true; z.st = Z_WALK; z.yaw = 0; g_G.zs.push_back(z); }
            g_E.crawler.maxUp = 0; { int d0 = psx::g_insaneDropped, shots = 0; for (int f = 0; f < 450 && shots < 3; f++) { stepc(1); float d = len(g_G.zs[0].pos - g_G.pos);
                if ((shots == 0 && d < 4) || (shots == 1 && d < 2.4f) || (shots == 2 && d < 1.8f)) { g_G.render(cv); snprintf(fn, sizeof fn, "test_results/crawler_yardA_%d.png", shots); writePng(fn, cv.px.data(), cv.w, cv.h, 2); shots++; } }
              LOG("crawler: in yardA, %d polygons too close to the camera dropped (no spikes), cam %s", psx::g_insaneDropped - d0, g_G.cam >= 0 ? sc.cams[g_G.cam].name.c_str() : "-");
              LOG("crawler: highest bone %.2f m above the yard floor (%s)", g_E.crawler.maxUp, g_E.crawler.maxUp < 2.5f ? "ok" : "SPIKE"); }
            // the worm: slithers in to spitting range and sprays bile; a hit poisons you, the ECG goes purple and drains you
            memset(g_in.down, 0, sizeof g_in.down); startPlay(yf, P(42.5f, -47), PI); g_G.zs.clear();
            { Game::Zombie z; z.floor = yf; z.seed = 1.1f; z.look = ZK_WORM; z.pos = V(42.5f, g_G.pos.y, -57); z.hp = 8; z.aware = true; z.st = Z_WALK; z.yaw = PI; z.name = "worm"; g_G.zs.push_back(z); }
            g_G.yaw = 0; { int f = 0, hp0 = g_G.hp; float closest = 99; bool picA = false, picS = false;
              for (; f < 400 && g_G.poisonT <= 0; f++) { stepc(1); auto& W = g_G.zs[0]; closest = tmin(closest, len(W.pos - g_G.pos));
                if (!picA && W.st == Z_WALK && len(W.pos - g_G.pos) < 8) { picA = true; g_G.render(cv); writePng("test_results/worm_yard.png", cv.px.data(), cv.w, cv.h, 2); }
                if (!picS && W.st == Z_ATTACK && W.stT > .7f) { picS = true; g_G.render(cv); writePng("test_results/worm_spit.png", cv.px.data(), cv.w, cv.h, 2); } }
              LOG("worm: came to %.1f m (keeps its distance), %s after %.1f s, hp %d -> %d", closest, g_G.poisonT > 0 ? "poisoned you" : "NEVER hit you", f / 30.0f, hp0, g_G.hp);
              g_G.zs[0].cool = 99; g_G.zs[0].st = Z_IDLE; g_G.zs[0].aware = false; int h1 = g_G.hp; stepc(150); g_G.render(cv); writePng("test_results/worm_poison_hud.png", cv.px.data(), cv.w, cv.h, 2);
              LOG("worm: poisoned for 5 s: hp %d -> %d (%s), label POISON while it lasts", h1, g_G.hp, g_G.hp < h1 ? "drains" : "NO DRAIN");
              g_G.hp = 3; g_G.poisonT = 20; stepc(600); LOG("worm: poison at 3 hp for 20 s leaves you at %d hp (%s), poison %s", g_G.hp, g_G.hp >= 1 && g_G.deadT < 0 ? "never kills" : "KILLED", g_G.poisonT <= 0 ? "worn off" : "still on"); } } }
        // only the room you're in is live: from the hall, the clerk in the office (behind a closed door) is neither moved nor drawn
        { memset(g_in.down, 0, sizeof g_in.down); startPlay(sc.spawnFloor, sc.spawn, sc.spawnYaw); int live = 0, tot = 0; std::string names;
          for (auto& z : g_G.zs) { z.aware = true; if (z.floor == g_G.floor) { tot++; if (g_G.here(z)) { live++; names += " " + z.name; } } }
          vec3 c0 = V(0, 0, 0); for (auto& z : g_G.zs) if (z.name == "clerk") c0 = z.pos; step(60); vec3 c1 = c0; for (auto& z : g_G.zs) if (z.name == "clerk") c1 = z.pos;
          LOG("areas: in the hall %d of %d zombies on this floor are live (%s ), the office clerk moved %.2f m in 2 s", live, tot, names.c_str(), len(c1 - c0)); }
        memset(g_in.down, 0, sizeof g_in.down); startPlay(sc.spawnFloor, sc.spawn, sc.spawnYaw); g_G.zs.resize(1); g_G.camLocked = false; auto& Z = g_G.zs[0];
        LOG("zombie: %s at %.2f %.2f, %d shots to kill", Z.name.c_str(), Z.pos.x, Z.pos.z, Z.hp); step(5); shotPng("zombie_idle");
        { step(30); bool still = Z.aware; float dz = len(Z.pos - g_G.pos);   // awareness rings: standing quietly at ~4 m (inside quiet, outside sense)
          Game::Zombie probe = Z; probe.aware = false; probe.pos = g_G.pos + V(10, 0, 0); g_G.zs.push_back(probe); Game::Zombie& P_ = g_G.zs.back();
          g_G.makeNoise(g_G.pos, Game::NOISE_STEP); bool farRun = P_.aware; g_G.makeNoise(g_G.pos, Game::NOISE_LOUD); bool farShot = P_.aware; g_G.zs.pop_back();
          bool runNear = g_G.zs[0].aware;
          LOG("zombie: rings %.1f/%.1f/%.1f m - standing still %.1f m away it is %s; running there %s; at 10 m running %s, a shot %s",
              Z.senseR, Z.quietR, Z.loudR, dz, still ? "AWARE (wrong)" : "unaware (ok)", runNear ? "wakes it (ok)" : "does NOT", farRun ? "WAKES it (wrong)" : "goes unheard (ok)", farShot ? "wakes it (ok)" : "does NOT"); }
        int f = 0; for (; f < 300 && len(Z.pos - g_G.pos) > 2.4f; f++) step(1);
        LOG("zombie: aware %d, came to %.2f m of you after %.1f s (state %d)", (int)Z.aware, len(Z.pos - g_G.pos), f / 30.0f, Z.st); shotPng("zombie_approach");
        float yaw0 = g_G.yaw; g_in.down[VK_SPACE] = true; step(12); LOG("zombie: aiming turned you from %.0f to %.0f deg", yaw0 * 180 / PI, g_G.yaw * 180 / PI); shotPng("zombie_aim");
        int shots = 0; for (; shots < 10 && Z.st != Z_DEAD; shots++) { if (shots > 0 && Z.st != Z_HURT) { g_in.down[VK_SPACE] = false; step(1); g_in.down[VK_SPACE] = true; step(10); } g_in.down[VK_CONTROL] = true; step(1); g_in.down[VK_CONTROL] = false; if (shots == 0) { step(3); shotPng("zombie_hit"); step(12); } else step(15); }
        LOG("zombie: %s after %d shots (%d hit), you at %d hp", Z.st == Z_DEAD ? "down" : "STILL UP", shots, g_G.shotsHit, g_G.hp); step(6); shotPng("zombie_falling");
        g_in.down[VK_SPACE] = false; step(90); shotPng("zombie_dead");
        // pillar: you stand on one side of pillar E, the zombie on the other; it has to walk around
        { memset(g_in.down, 0, sizeof g_in.down); startPlay(sc.spawnFloor, P(7.0f, 4.6f), 0); g_G.zs.resize(1); auto& Zp = g_G.zs[0];
          Zp.pos = V(7.0f, g_G.pos.y, 2.4f); Zp.yaw = PI; Zp.aware = true; Zp.hp = 5; g_G.zs[0].st = Z_WALK; float best = 1e9f; int f2 = 0;
          for (; f2 < 450 && g_G.bites < 1 && len(Zp.pos - g_G.pos) > 1.05f; f2++) { step(1); best = tmin(best, len(Zp.pos - g_G.pos)); }
          LOG("zombie: around the pillar -> %s, %.2f m from you after %.1f s (path %d pts)", len(Zp.pos - g_G.pos) <= 1.1f || g_G.bites ? "REACHED YOU" : "STUCK", len(Zp.pos - g_G.pos), f2 / 30.0f, (int)Zp.path.size());
          shotPng("zombie_pillar"); }
        // bite: stand right in front of it and do nothing
        startPlay(sc.spawnFloor, P(6.5f, 5.6f), PI / 2); g_G.zs[0].pos = g_G.pos + V(.75f, 0, -.55f); g_G.zs[0].yaw = atan2f(-.75f, .55f); g_G.zs[0].aware = true; bool pic = false;
        for (int c = 0; c < (int)sc.cams.size(); c++) if (sc.cams[c].name == "hallB") { g_G.cam = c; g_G.camLocked = true; }
        for (f = 0; f < 200 && g_G.bites < 1; f++) { step(1); if (!pic && g_G.zs[0].st == Z_ATTACK && g_G.zs[0].stT > .5f) { pic = true; shotPng("zombie_bite"); } }
        LOG("zombie: bit you after %.1f s, you at %d hp", f / 30.0f, g_G.hp);
        for (f = 0; f < 900 && g_G.deadT < 0; f++) step(1); step(25); shotPng("death_slowmo_bite"); step(170); LOG("zombie: you %s after %d bites", g_G.deadT >= 0 ? "died" : "LIVED", g_G.bites); shotPng("you_died");
        g_in.hit[VK_RETURN] = true; step(1); LOG("zombie: Enter restarts: hp %d, zombie hp %d", g_G.hp, g_G.zs[0].hp);
        { float moved[2]; std::string ty = ZK_NAMES[g_G.zs[0].look];   // the editor's per-type speed: x2 should cover about twice the ground
          for (int r = 0; r < 2; r++) { if (r) g_E.sc.mobSpeed[ty] = 2; startPlay(sc.spawnFloor, P(6.5f, 5.6f), PI / 2); g_G.zs[0].pos = g_G.pos + V(-4.5f, 0, 0); g_G.zs[0].aware = true; step(45);
              vec3 p0 = g_G.zs[0].pos; step(51); moved[r] = len(g_G.zs[0].pos - p0); LOG("zombie speed: run %d state %d here %d walk %d", r, g_G.zs[0].st, (int)g_G.here(g_G.zs[0]), (int)sc.walk(sc.spawnFloor, g_G.zs[0].pos.x, g_G.zs[0].pos.z)); }
          { float turned[2]; float keep = g_E.sc.turnOf(ty);   // turning: the same zombie made to face away, how far it comes round in half a second
            for (int r = 0; r < 2; r++) { g_E.sc.mobSpeed.erase(ty); if (r) g_E.sc.mobTurn[ty] = 3; else g_E.sc.mobTurn.erase(ty); startPlay(sc.spawnFloor, P(6.5f, 5.6f), PI / 2); g_G.zs[0].pos = g_G.pos + V(-4.5f, 0, 0); g_G.zs[0].aware = true; step(20);
                vec3 to = g_G.pos - g_G.zs[0].pos; float want = atan2f(to.x, -to.z); g_G.zs[0].yaw = want + 2.5f; float y0 = g_G.zs[0].yaw; step(15); turned[r] = fabsf(wrapAngle(g_G.zs[0].yaw - y0)) * 180 / PI; }
            if (fabsf(keep - 1) > .001f) g_E.sc.mobTurn[ty] = keep; else g_E.sc.mobTurn.erase(ty);
            LOG("zombie turning: %s came round %.0f deg at x1, %.0f deg at x3 in 0.5 s (%s); crawler default x%.2f", ty.c_str(), turned[0], turned[1], turned[1] > turned[0] * 1.8f ? "ok" : "NOT FASTER", g_E.sc.turnOf("crawler")); }
          g_E.sc.mobSpeed.erase(ty); Scene c4; c4.parse("speed " + ty + " 1.75\n"); std::string tx = c4.text();
          LOG("zombie speed: %s moved %.2f m at x1, %.2f m at x2 (%s); saved as \"%s\"", ty.c_str(), moved[0], moved[1], moved[1] > moved[0] * 1.5f ? "ok" : "NOT FASTER", tx.find("speed " + ty + " 1.75") != std::string::npos ? "speed line kept" : "LOST"); }
        // stun buildup: hits in quick succession, then spaced out so the bar drains between them
        { auto& sc = g_E.sc; startPlay(sc.spawnFloor, P(6.5f, 5.6f), PI / 2); auto& z = g_G.zs[0]; z.pos = g_G.pos + V(-6, 0, 0); z.aware = false; z.st = Z_IDLE;
          std::string ty = ZK_NAMES[z.look]; auto s = sc.stunOf(ty); int hits = 0, st0 = g_G.stuns; std::string ats; char b[32]; snprintf(b, 32, "%.2f", z.stunAt); ats = b;
          for (int i = 0; i < 12; i++) { g_G.addStun(z, Game::STUN_PISTOL); hits++; if (z.st == Z_HURT) { snprintf(b, 32, " %.2f", z.stunAt); ats += b; z.st = Z_IDLE; } }
          int quick = g_G.stuns - st0; st0 = g_G.stuns; z.stun = 0;
          for (int i = 0; i < 8; i++) { g_G.addStun(z, Game::STUN_PISTOL); z.st = Z_IDLE; for (int k = 0; k < 120; k++) z.stun = tmax(0.0f, z.stun - s.decay / 60); }
          LOG("stun: %s threshold %.1f-%.1f, drain %.1f/s: 12 quick pistol hits -> %d stuns (%s); thresholds rolled %s; 8 hits 2 s apart -> %d stuns (%s)", ty.c_str(), s.mn, s.mx, s.decay, quick,
              quick > 0 && quick < 12 ? "not every hit, ok" : "WRONG", ats.c_str(), g_G.stuns - st0, s.mn > 1 ? (g_G.stuns - st0 == 0 ? "drained, ok" : "WRONG") : "min 1: every hit");
          Scene c5; c5.parse("stun " + ty + " 2.50 4.00 0.30\n"); LOG("stun: scene line %s", c5.text().find("stun " + ty + " 2.50 4.00 0.30") != std::string::npos ? "kept" : "LOST"); }
        // blood is lit: a pool half in the flashlight beam, with the light off and on
        { memset(g_in.down, 0, sizeof g_in.down); startPlay(sc.spawnFloor, P(6.2f, 5.0f), -PI / 2 - .35f); g_G.zs.resize(1); auto& Zb = g_G.zs[0]; Zb.pos = g_G.pos + fwdOf(g_G.yaw) * 2.6f; Zb.st = Z_DEAD; Zb.stT = 5; Zb.poolR = .8f; Zb.yaw = g_G.yaw;
          g_G.update(1 / 30.0f); Zb.poolR = .8f; int pc = -1; float bestD = 1e9f;
          for (int c = 0; c < (int)sc.cams.size(); c++) { psx::Gte gg = g_E.camGte(c); float sx, sy, sz; vec3 pp = Zb.pos - fwdOf(Zb.yaw) * .45f; if (sc.cams[c].floor == 0 && gg.project(pp, sx, sy, sz) && sx > 20 && sx < 300 && sy > 20 && sy < 220 && sz < bestD) { bestD = sz; pc = c; } }
          if (pc >= 0) { g_G.cam = pc; g_G.camLocked = true; }
          auto poolPx = [&]() { psx::Gte gg = g_E.camGte(g_G.cam); float sx, sy, sz; vec3 pp = Zb.pos - fwdOf(Zb.yaw) * .45f + V(0, .01f, 0); if (!gg.project(pp, sx, sy, sz)) return 0; u32 c = cv.px[(int)sy * cv.w + (int)sx]; return (int)(c & 255); };
          g_G.torch = false; g_G.render(cv); int off = poolPx(); writePng("test_results/blood_dark.png", cv.px.data(), cv.w, cv.h, 2);
          g_G.torch = true; g_G.render(cv); int on = poolPx(); writePng("test_results/blood_flashlight.png", cv.px.data(), cv.w, cv.h, 2);
          LOG("blood: pool centre red %d in the dark, %d in the flashlight (was a fixed 70 before)", off, on); }
        // first person: Q 3.5 m from the zombie -> fade out, bake, fade in, shoot it through the crosshair, fade back
        { memset(g_in.down, 0, sizeof g_in.down); startPlay(sc.spawnFloor, P(3.0f, 3.0f), PI / 2); g_G.zs.resize(1); auto& Zf = g_G.zs[0]; Zf.pos = g_G.pos + V(3.5f, 0, .4f); Zf.yaw = -PI / 2; Zf.st = Z_IDLE; Zf.hp = 5; Zf.aware = false;
          step(2); g_in.hit['Q'] = true; step(1); LOG("fp: Q -> phase %d (target %d)", g_G.fpPhase, g_G.fpTarget);
          step(5); shotPng("fp_fadeout");
          int w = 0; while (g_G.fpPhase < 3 && w < 2000) { step(1); Sleep(5); w++; } LOG("fp: baked the first-person view in %.0f ms", g_G.fpBakeMs);
          step(4); shotPng("fp_fadein"); step(10);
          auto aimAt = [&](float h) { float sx, sy, sz; vec3 p = Zf.pos + V(0, h, 0); if (g_G.E->fpG.project(p, sx, sy, sz)) { g_in.mx = (int)sx; g_in.my = (int)sy; } };
          aimAt(1.1f); step(1); shotPng("fp_aim"); int shots = 0, hits0 = g_G.shotsHit;
          g_in.rb = true; step(3); LOG("fp: gun %.0f%% up after 0.1 s", g_G.gunUp * 100); step(5); shotPng("fp_gun_raising"); step(8); shotPng("fp_gun_up");   // right mouse: gun up (takes a moment)
          for (; shots < 12 && Zf.st != Z_DEAD; shots++) { aimAt(shots == 2 ? 1.62f : 1.1f); g_in.lbHit = true; step(1); g_in.lbHit = false; if (shots == 0) { float y0 = g_G.aimY, x0 = g_G.aimX; LOG("fp: recoil moved the crosshair %.1f px %s, %.1f px %s of the mouse", fabsf(g_G.chY - y0), g_G.chY < y0 ? "UP" : "DOWN", fabsf(g_G.chX - x0), g_G.chX < x0 ? "left" : "right"); step(2); shotPng("fp_shot");
                  float ky = g_G.kickY; g_in.mx += 6; step(1); LOG("fp: moved the mouse 6 px right: the crosshair is still %.1f px above the mouse (kick kept, was %.1f)", -(g_G.chY - g_G.aimY), -ky); step(9); } else step(12); }
          g_in.rb = false;
          LOG("fp: zombie %s after %d shots (%d hit, one aimed at the head), you at %d hp", Zf.st == Z_DEAD ? "down" : "STILL UP", shots, g_G.shotsHit - hits0, g_G.hp);
          step(20); shotPng("fp_kill"); int f2 = 0; while (g_G.fpPhase && f2 < 300) { step(1); f2++; }
          LOG("fp: back to the room camera %.1f s after the kill (phase %d, camera %s)", (f2 + 20) / 30.0f, g_G.fpPhase, sc.cams.empty() ? "-" : sc.cams[g_G.cam].name.c_str()); step(2); shotPng("fp_back");
          // Q anywhere: facing the clock on the hall's west wall, look at it (left click, gun down)
          auto waitIn = [&]() { int w2 = 0; while (g_G.fpPhase != 4 && w2 < 3000) { step(1); Sleep(2); w2++; } };
          auto clickAt = [&](vec3 p) { float sx, sy, sz; if (!g_G.E->fpG.project(p, sx, sy, sz)) { LOG("fp: target not in view"); return; } g_in.mx = (int)sx; g_in.my = (int)sy; step(1); g_in.lbHit = true; step(1); g_in.lbHit = false; };
          startPlay(0, P(4.2f, 4.7f), atan2f(0.08f - 4.2f, -(3.5f - 4.7f))); g_G.zs.clear(); step(1); g_in.hit['Q'] = true; step(1); LOG("fp: Q with no zombie near: phase %d (target %d)", g_G.fpPhase, g_G.fpTarget); waitIn();
          g_in.hit['W'] = true; step(1); waitIn(); step(2);   // look up a little
          clickAt(V(0.08f, 2.4f, 3.5f)); LOG("fp: investigate the clock -> \"%s\"", g_G.note.c_str()); step(3); shotPng("fp_clock");
          LOG("fp: notes now %d: %s", (int)g_G.notes.size(), g_G.notes.empty() ? "-" : g_G.notes.back().c_str());
          // the key on the bench: look down (S), click it
          g_in.hit['Q'] = true; step(1); for (int k = 0; k < 40 && g_G.fpPhase; k++) step(1);   // out, walk over to the bench (notes are kept), back in looking down
          g_G.pos = V(1.75f, 0, 4.7f); g_G.yaw = -PI / 2; g_in.hit['Q'] = true; step(1); waitIn(); g_in.hit['S'] = true; step(1); waitIn(); g_in.hit['S'] = true; step(1); waitIn(); step(2); shotPng("fp_key");
          clickAt(V(0.62f, 0.46f, 4.7f)); LOG("fp: investigate the key -> \"%s\", items: %s", g_G.note.c_str(), g_G.inventory.empty() ? "(none)" : g_G.inventory.back().c_str()); step(3); shotPng("fp_key_taken");
          g_in.hit[VK_TAB] = true; step(1); shotPng("fp_notes"); g_in.hit[VK_TAB] = true; step(1);
          g_in.hit['A'] = true; step(1); waitIn(); LOG("fp: turned left, yaw now %.0f deg", g_G.yaw * 180 / PI); g_in.hit['Q'] = true; step(1); for (int k = 0; k < 40 && g_G.fpPhase; k++) step(1); LOG("fp: Q leaves: phase %d", g_G.fpPhase);
          // the ECG under the condition text, one shot per state
          for (int h : { 100, 50, 15, 3 }) { startPlay(sc.spawnFloor, P(3.0f, 3.0f), PI / 2); g_G.zs.clear(); g_G.hp = h; step(4); Sleep(300); step(1);
            char nm[32]; snprintf(nm, sizeof nm, "ecg_%d", h); shotPng(nm); }
          { Canvas ec; ec.resize(psx::SW, psx::SH); for (int k = 0; k < 3; k++) { ec.fill(0, 0, 320, 240, 0); g_G.hp = 0; g_G.drawHealth(ec); if (k < 2) Sleep(1200); }
            writePng("test_results/ecg_dead.png", ec.px.data(), ec.w, ec.h, 3); }
          g_G.hp = 100; LOG("ecg: stable / injured / critical / dead shots written");
          // the corridor's black fog: a zombie walking out of it, seen from corrW (baked picture + live figures fogged alike)
          { int ci = -1, ri = sc.roomAt(0, P(16, 3)); for (size_t k = 0; k < sc.cams.size(); k++) if (sc.cams[k].name == "corrW") ci = (int)k;
            if (ci >= 0 && ri >= 0) {
              auto shoot = [&](const char* nm, bool torch = true) { startPlay(0, P(12.2f, 3.3f), PI / 2); g_G.zs.clear(); Game::Zombie z; z.name = "zombie"; z.floor = 0; z.pos = V(17.8f, 0, 3.0f); z.yaw = -PI / 2; g_G.zs.push_back(z);
                g_G.torch = torch; g_G.cam = ci; g_G.camLocked = true; for (int k = 0; k < 30; k++) { g_G.zs[0].pos = V(17.8f, 0, 3.0f); g_G.zs[0].aware = false; step(1); } shotPng(nm); };
              shoot("fog_corridor_dark", false); psx::S.video = false; shoot("video_off"); psx::S.video = true; shoot("fog_corridor");
              LOG("fog: flashlight clears the fog in its cone (beam %.2f)", g_E.beamAmt); LOG("fog: corridor %s (start %.1f m, end %.1f m), camera corrW %s, fog now %.1f-%.1f m", sc.rooms[ri].fog ? "has its own fog" : "uses the scene fog", sc.rooms[ri].fogNear, sc.rooms[ri].fogFar, g_E.fresh(ci) ? "baked" : "real-time", g_E.fog.nearM, g_E.fog.farM);
              bool was = sc.rooms[ri].fog; sc.rooms[ri].fog = false; shoot("fog_corridor_off"); sc.rooms[ri].fog = was;
              startPlay(0, P(5, 3.5f), 0); LOG("fog: back in the hall the fog is %.1f-%.1f m (scene default)", g_E.fog.nearM, g_E.fog.farM); g_G.camLocked = false; } } }
    }
    // editor, with a room selected and the room window
    g_Ed.E = &g_E; g_Ed.opened(); g_in.mx = 300; g_in.my = 300; g_Ed.frame(cv, 1280, 900, 1 / 60.0f); g_Ed.select({ T_ROOM, 0 }); g_Ed.frame(cv, 1280, 900, 1 / 60.0f); writePng("test_results/editor.png", cv.px.data(), cv.w, cv.h, 1);
    g_Ed.select({ T_ENEMY, 0 }); g_Ed.frame(cv, 1280, 900, 1 / 60.0f); writePng("test_results/editor_enemy_rings.png", cv.px.data(), cv.w, cv.h, 1); g_Ed.select({ T_ROOM, 0 });
    { std::string before = sc.text(); g_Ed.tool = TOOL_PROP; g_Ed.select(Sel()); g_in.mx = 600; g_in.my = 400; g_Ed.frame(cv, 1280, 900, 1 / 60.0f); size_t nb = sc.boxes.size();
      g_Ed.placeAt(TOOL_PROP, P(12, 3)); g_Ed.frame(cv, 1280, 900, 1 / 60.0f); writePng("test_results/editor_props.png", cv.px.data(), cv.w, cv.h, 1);
      LOG("prop tool: picked %s, placed %s (%d boxes -> %d), size %.2f x %.2f x %.2f", g_Ed.propPick.c_str(), sc.boxes.size() > nb ? sc.boxes.back().name.c_str() : "NOTHING", (int)nb, (int)sc.boxes.size(), sc.boxes.back().w, sc.boxes.back().d, sc.boxes.back().h);
      g_Ed.restore(before); g_Ed.tool = TOOL_SELECT; g_Ed.select(Sel()); }
    // multi-select and delete: two enemies and a light go in one go, one undo restores them
    { std::string before = sc.text(); size_t ne = sc.enemies.size(), nl = sc.lights.size(); g_Ed.select({ T_ENEMY, 0 }); g_Ed.toggleMore({ T_ENEMY, 1 }); g_Ed.toggleMore({ T_LIGHT, 0 });
      g_Ed.frame(cv, 1280, 900, 1 / 60.0f); writePng("test_results/editor_multisel.png", cv.px.data(), cv.w, cv.h, 1); g_Ed.deleteSel();
      size_t ne1 = sc.enemies.size(), nl1 = sc.lights.size(); g_Ed.restore(g_Ed.undo.back()); g_Ed.undo.pop_back();
      LOG("editor: multi-delete removed %d enemies and %d light, undo %s", (int)(ne - ne1), (int)(nl - nl1), sc.text() == before ? "restored them" : "DIFFERENT"); g_Ed.restore(before); g_Ed.select(Sel()); }
    g_Ed.select({ T_DOOR, 0 }); g_Ed.frame(cv, 1280, 900, 1 / 60.0f); writePng("test_results/editor_door.png", cv.px.data(), cv.w, cv.h, 1);
    g_Ed.select({ T_ROOM, 0 }); g_Ed.roomView(cv, 660, 640, .5f); writePng("test_results/room_window.png", cv.px.data(), cv.w, cv.h, 1);
    g_Ed.floor = 1; g_Ed.select(Sel()); g_Ed.needFit = true; g_Ed.frame(cv, 1280, 900, 1 / 60.0f); writePng("test_results/editor_2f.png", cv.px.data(), cv.w, cv.h, 1);
    // editing: rotate, nudge and undo a box, rename through a field, check the scene is unchanged after undoing everything
    { std::string before = sc.text(); g_Ed.floor = 0; g_Ed.select({ T_BOX, 2 }); g_Ed.rotateSel(15); g_Ed.duplicateSel(); g_Ed.buildFields(); g_Ed.beginEdit(0); g_Ed.editBuf = "renamed"; g_Ed.commitEdit();
      LOG("edit: box rotated to %.0f, copy named %s", sc.boxes[2].yaw, sc.boxes.back().name.c_str()); while (!g_Ed.undo.empty()) { std::string t = g_Ed.undo.back(); g_Ed.undo.pop_back(); g_Ed.restore(t); } LOG("edit: undo all -> %s", sc.text() == before ? "scene restored" : "SCENE DIFFERS"); }
    // wall gaps: draw a room next to storage with sloppy corners, it must land exactly one wall thickness away
    { std::string before = sc.text(); g_Ed.floor = 0; g_Ed.zoom = 28; g_Ed.drawPts.clear(); P2 raw[4] = { P(5.15f, 7.22f), P(9.0f, 7.4f), P(9.0f, 11.1f), P(5.2f, 11.0f) };
      for (auto& p : raw) { g_Ed.drawPts.push_back(g_Ed.snapRoomPt(p, -1)); LOG("gap: click %.2f %.2f -> %.2f %.2f", p.x, p.z, g_Ed.drawPts.back().x, g_Ed.drawPts.back().z); } g_Ed.finishRoom(); const Room& r = sc.rooms.back(); std::string pts; for (auto& p : r.pts) { char b[48]; snprintf(b, sizeof b, " (%.2f %.2f)", p.x, p.z); pts += b; }
      LOG("gap: new room corners%s (storage ends at x 5, hall at z 7; wall gap %.2f)", pts.c_str(), sc.wallT);
      g_Ed.select({ T_ROOM, (int)sc.rooms.size() - 1 }); g_Ed.frame(cv, 1280, 900, 1 / 60.0f); writePng("test_results/editor_gap.png", cv.px.data(), cv.w, cv.h, 1);
      // door: slide the office door 1.5 m east along its wall, then drop it on the corridor's end wall
      int di = sc.doorByName("office door"); Opening o = sc.openings[di]; Opening t = o; bool ok1 = g_Ed.fitOpening(t, add2(o.a, P(1.5f, .4f)), add2(o.b, P(1.5f, .4f)), len2d(sub2(o.b, o.a)));
      LOG("door slide: %s -> %.2f %.2f .. %.2f %.2f depth %.2f", ok1 ? "ok" : "FAILED", t.a.x, t.a.z, t.b.x, t.b.z, t.depth);
      t = o; bool ok2 = g_Ed.fitOpening(t, P(10.5f, 3.f), P(11.5f, 3.f), len2d(sub2(o.b, o.a))); LOG("door hop: %s -> %.2f %.2f .. %.2f %.2f depth %.2f", ok2 ? "ok" : "FAILED", t.a.x, t.a.z, t.b.x, t.b.z, t.depth);
      g_Ed.restore(before); g_Ed.undo.clear(); }
    // rectangle rooms: five overlapping drags make one S-shaped hallway, then a cut takes a notch out of it
    { std::string before = sc.text(); g_Ed.floor = 0; g_Ed.select(Sel()); g_in.lb = false; g_Ed.needFit = true; g_Ed.frame(cv, 1280, 900, 1 / 60.0f); size_t n0 = sc.rooms.size();
      auto at = [&](float x, float z) { g_in.mx = (int)lroundf(g_Ed.sx(x)); g_in.my = (int)lroundf(g_Ed.sy(z)); };
      auto rect = [&](float x0, float z0, float x1, float z1) { g_Ed.select(Sel()); g_Ed.tool = TOOL_ROOM; at(x0, z0); g_Ed.frame(cv, 1280, 900, 1 / 60.0f); g_in.lb = g_in.lbHit = true; g_Ed.frame(cv, 1280, 900, 1 / 60.0f); g_in.lbHit = false;
          for (int k = 1; k <= 4; k++) { at(x0 + (x1 - x0) * k / 4, z0 + (z1 - z0) * k / 4); g_Ed.frame(cv, 1280, 900, 1 / 60.0f); } g_in.lb = false; g_Ed.frame(cv, 1280, 900, 1 / 60.0f); };
      rect(11, 5, 19, 6); rect(17.5f, 5, 19, 7.5f); rect(12, 6.5f, 19, 7.5f); rect(12, 6.5f, 13.5f, 9.5f); rect(12, 8.5f, 20, 9.5f);
      int ri = (int)sc.rooms.size() - 1; std::string pts; for (auto& p : sc.rooms[ri].pts) { char b[40]; snprintf(b, sizeof b, " (%g %g)", p.x, p.z); pts += b; }
      LOG("rect rooms: %d new room(s) from 5 drags, %d corners, area %.2f m2 (expect 25.25):%s", (int)(sc.rooms.size() - n0), (int)sc.rooms[ri].pts.size(), fabsf(polyArea(sc.rooms[ri].pts)), pts.c_str());
      g_Ed.select(Sel()); g_Ed.tool = TOOL_ROOM; at(14, 3); g_Ed.frame(cv, 1280, 900, 1 / 60.0f); g_in.lb = g_in.lbHit = true; g_Ed.frame(cv, 1280, 900, 1 / 60.0f); g_in.lbHit = false; at(16, 5.5f); g_Ed.frame(cv, 1280, 900, 1 / 60.0f);
      writePng("test_results/editor_rect.png", cv.px.data(), cv.w, cv.h, 1);
      g_in.lb = false; g_Ed.rectDrag = false; g_Ed.rectA = P(15, 9); g_Ed.rectB = P(16, 10); g_Ed.finishRect(true);
      LOG("rect cut: %d corners, area %.2f m2 (expect 24.75)", (int)sc.rooms[ri].pts.size(), fabsf(polyArea(sc.rooms[ri].pts)));
      g_Ed.tool = TOOL_SELECT; g_Ed.select({ T_ROOM, ri }); g_Ed.frame(cv, 1280, 900, 1 / 60.0f); writePng("test_results/editor_rect_cut.png", cv.px.data(), cv.w, cv.h, 1);
      g_Ed.restore(before); g_Ed.undo.clear(); }
    // property cells: a box's fields, scrolled with the wheel over the panel (find the "y" cell of position by scanning the panel)
    { std::string before = sc.text(); int bi = -1; for (size_t i = 0; i < sc.boxes.size(); i++) if (sc.boxes[i].floor == 0) { bi = (int)i; break; }
      if (bi >= 0) { g_Ed.floor = 0; g_Ed.tool = TOOL_SELECT; g_Ed.select({ T_BOX, bi }); g_in.lb = false; g_Ed.frame(cv, 1280, 900, 1 / 60.0f); float y0 = sc.boxes[bi].y, x0 = sc.boxes[bi].c.x; int hitY = 0, hitX = 0;
        // the panel row whose label is "position x y z": wheel up 3 over its second cell (y), then 2 down over its first (x)
        for (int py = 520; py < 800 && !hitY; py += 2) { g_in.mx = g_Ed.mapW + 8 + 104 + (1280 - g_Ed.mapW - 16 - 104) / 2; g_in.my = py; g_in.wheel = 1; float b4 = sc.boxes[bi].y; g_Ed.frame(cv, 1280, 900, 1 / 60.0f); if (sc.boxes[bi].y != b4) hitY = py; else if (g_in.wheel == 0) { g_Ed.restore(before); g_Ed.select({ T_BOX, bi }); } }
        g_in.wheel = 0; if (hitY) { g_in.my = hitY; for (int k = 0; k < 2; k++) { g_in.wheel = 1; g_Ed.frame(cv, 1280, 900, 1 / 60.0f); } }
        float yAfter = sc.boxes[bi].y; if (hitY) { g_in.mx = g_Ed.mapW + 8 + 104 + 20; g_in.my = hitY; g_in.wheel = -2; g_Ed.frame(cv, 1280, 900, 1 / 60.0f); hitX = 1; } g_in.wheel = 0;
        g_Ed.frame(cv, 1280, 900, 1 / 60.0f); writePng("test_results/editor_fields.png", cv.px.data(), cv.w, cv.h, 1);
        LOG("fields: box %s raised %.2f -> %.2f (3 wheel notches), x %.2f -> %.2f (2 notches down), %d field rows", sc.boxes[bi].name.c_str(), y0, yAfter, x0, sc.boxes[bi].c.x, (int)g_Ed.fields.size()); (void)hitX; }
      g_Ed.restore(before); g_Ed.undo.clear(); }
    // edge drag: grab storage's east wall with the mouse and pull it 1.5 m east
    { std::string before = sc.text(); g_Ed.floor = 0; g_Ed.select(Sel()); g_Ed.tool = TOOL_SELECT; g_in.lb = false; g_Ed.needFit = true; g_Ed.frame(cv, 1280, 900, 1 / 60.0f);
      auto at = [&](float x, float z) { g_in.mx = (int)lroundf(g_Ed.sx(x)); g_in.my = (int)lroundf(g_Ed.sy(z)); };
      at(5.0f, 9.15f); g_Ed.frame(cv, 1280, 900, 1 / 60.0f); g_in.lb = g_in.lbHit = true; g_Ed.frame(cv, 1280, 900, 1 / 60.0f); g_in.lbHit = false;      for (int k = 1; k <= 6; k++) { at(5.0f + 1.5f * k / 6, 9.15f); g_Ed.frame(cv, 1280, 900, 1 / 60.0f); } writePng("test_results/editor_edge.png", cv.px.data(), cv.w, cv.h, 1);
      g_in.lb = false; g_Ed.frame(cv, 1280, 900, 1 / 60.0f); int st = -1; for (size_t i = 0; i < sc.rooms.size(); i++) if (sc.rooms[i].name == "storage") st = (int)i;
      std::string pts; if (st >= 0) for (auto& p : sc.rooms[st].pts) { char b[48]; snprintf(b, sizeof b, " (%.2f %.2f)", p.x, p.z); pts += b; } LOG("edge drag: storage corners now%s", pts.c_str());
      g_Ed.restore(before); g_Ed.undo.clear(); g_Ed.select(Sel()); }
    // side view: grab the big crate in storage there and lift it 1 m, then raise the storage light
    { std::string before = sc.text(); int bi = -1; for (size_t i = 0; i < sc.boxes.size(); i++) if (sc.boxes[i].name == "crate big") bi = (int)i;
      if (bi >= 0) { g_Ed.select({ T_BOX, bi }); g_in.lb = false; g_Ed.frame(cv, 1280, 900, 1 / 60.0f); const Box& b = sc.boxes[bi];
        g_in.mx = g_Ed.SX(g_Ed.sideH(b.c)); g_in.my = g_Ed.SY(b.y + b.h * .5f); g_Ed.frame(cv, 1280, 900, 1 / 60.0f); g_in.lb = g_in.lbHit = true; g_Ed.frame(cv, 1280, 900, 1 / 60.0f); g_in.lbHit = false;
        int y0 = g_in.my; for (int k = 1; k <= 5; k++) { g_in.my = y0 - (int)lroundf(g_Ed.sk * k / 5); g_Ed.frame(cv, 1280, 900, 1 / 60.0f); } writePng("test_results/editor_side.png", cv.px.data(), cv.w, cv.h, 1);
        g_in.lb = false; g_Ed.frame(cv, 1280, 900, 1 / 60.0f); LOG("side view: crate big raised from 0 to %.2f m", sc.boxes[bi].y); }
      g_Ed.restore(before); g_Ed.undo.clear(); g_Ed.select(Sel()); }
    // vertex paint: grime on the hall floor and blood on a wall, brushed through the hallA camera view; then the bake and the flashlight show it
    { std::string before = sc.text(); int hc = -1; for (size_t i = 0; i < sc.cams.size(); i++) if (sc.cams[i].name == "hallA") hc = (int)i;
      if (hc >= 0) { g_Ed.floor = 0; g_Ed.select({ T_CAM, hc }); g_Ed.tool = TOOL_PAINT; g_in.lb = false; g_Ed.frame(cv, 1280, 900, 1 / 60.0f); int px0 = g_Ed.mapW + 8, pv = g_Ed.pv;
        auto stroke = [&](int preset, float r, float x0, float y0, float x1, float y1) { g_Ed.paintPreset = preset; const PaintPreset& p = PAINT_PRESETS[preset]; g_Ed.paintCol = V(p.r, p.g, p.b); g_Ed.paintR = r; g_Ed.paintAmt = 1;
            for (int k = 0; k <= 30; k++) { float f = k / 30.0f; g_in.mx = px0 + (int)((x0 + (x1 - x0) * f) * pv); g_in.my = 8 + (int)((y0 + (y1 - y0) * f) * pv); g_in.lb = true; g_in.lbHit = k == 0; g_Ed.frame(cv, 1280, 900, 1 / 60.0f); }
            g_in.lb = false; g_in.lbHit = false; g_Ed.frame(cv, 1280, 900, 1 / 60.0f); };
        stroke(1, .8f, 120, 200, 230, 215); stroke(2, .45f, 245, 105, 275, 135);
        g_in.mx = px0 + 270 * pv; g_in.my = 8 + 120 * pv; g_Ed.frame(cv, 1280, 900, 1 / 60.0f); writePng("test_results/editor_paint.png", cv.px.data(), cv.w, cv.h, 1);
        { int mn = 999, nf = 0; for (auto& rp : g_E.wm.polys) for (int i = 0; i < rp.n; i++) { int v = rp.pc[i][0] + rp.pc[i][1] + rp.pc[i][2]; if (v < mn) mn = v; if (rp.kind == K_FLOOR && v < 300) nf++; } LOG("paint: darkest mesh vertex %d/384, %d darkened floor vertices", mn, nf); }
        LOG("paint: %d painted lattice points, %d dabs, background now %s", (int)sc.paint.size(), g_Ed.paintDabs, g_E.fresh(hc) ? "fresh (WRONG)" : "stale");
        g_Ed.tool = TOOL_SELECT; Background bg = bakeCamera(sc, sc.cams[hc]); std::vector<u32> px(bg.c555.size()); for (size_t i = 0; i < px.size(); i++) px[i] = psx::from555(bg.c555[i]); writePng("test_results/paint_bake.png", px.data(), psx::SW, psx::SH, 2);
        if (hc < (int)g_E.bgs.size()) g_E.bgs[hc] = bg; startPlay(0, P(6.2f, 5.0f), -PI / 2 - .35f); g_G.zs.clear(); g_G.cam = hc; g_G.camLocked = true; g_G.update(1 / 30.0f); g_G.render(cv); writePng("test_results/paint_flashlight.png", cv.px.data(), cv.w, cv.h, 2);
        std::string t1 = sc.text(); Scene c3; c3.parse(t1); LOG("paint: round trip %s (%d points)", c3.paint == sc.paint ? "identical" : "DIFFERENT", (int)c3.paint.size()); }
      g_Ed.restore(before); g_Ed.undo.clear(); g_Ed.select(Sel()); g_Ed.tool = TOOL_SELECT; g_E.loadBgs(); }
    // sharing: only the changes since opening; applying them to the opened scene gives back the edited one
    { std::string base = sc.text(); Scene& s = sc;
      for (auto& b : s.boxes) if (b.name == "crate") b.c.x += .5f; for (auto& l : s.lights) if (l.name == "office lamp") l.name = "desk lamp";
      for (size_t i = 0; i < s.openings.size(); i++) if (s.openings[i].name == "office window") { s.openings.erase(s.openings.begin() + i); break; }
      Enemy z; z.name = "zombie 2"; z.p = P(15, 3); z.yaw = 1; s.enemies.push_back(z); s.rooms[1].pts[0].x -= .2f; s.brush(V(5, 0, 3), V(0, 1, 0), .6f, V(.3f, .3f, .3f), 1);
      std::string cur = s.text(); int n = 0; std::string d = Editor::makeDiff(base, cur, &n); Scene back; back.parse(Editor::applyDiff(base, "re changes\n" + d));
      LOG("share: %d changes, %d chars (whole scene %d chars), applied back: %s", n, (int)d.size(), (int)cur.size(), back.text() == cur ? "identical" : "DIFFERENT");
      FILE* f = fopen("test_results/share_changes.txt", "wb"); if (f) { fwrite(d.data(), 1, d.size(), f); fclose(f); } s.parse(base); s.rehash(); }
    LOG("shots done");
}

// a camera whose picture is missing or stale may already be baked for another scene (same room, same camera, same
// lights - e.g. the fresh default scene of a new build): look through every scenes\bake_* folder and reuse a match
static void borrowBakes() {
    Scene& sc = g_E.sc; std::string own = bakeDir(sc); int got = 0;
    for (int i = 0; i < (int)sc.cams.size(); i++) { if (g_E.fresh(i)) continue; u32 want = sc.camHash(sc.cams[i]);
        WIN32_FIND_DATAA fd; HANDLE h = FindFirstFileA("scenes\\bake_*", &fd); if (h == INVALID_HANDLE_VALUE) break;
        do { if (!(fd.dwFileAttributes & FILE_ATTRIBUTE_DIRECTORY)) continue; std::string d = std::string("scenes\\") + fd.cFileName; if (d == own) continue;
            Background bg; if (loadBackground(bg, d + "/" + sc.cams[i].name + ".rbg") && bg.hash == want) { g_E.bgs[i] = bg; saveBackground(bg, bgPath(sc, sc.cams[i])); got++; break; }
        } while (FindNextFileA(h, &fd)); FindClose(h); }
    if (got) LOG("reused %d baked backgrounds from other scenes", got);
}

int WINAPI WinMain(HINSTANCE hi, HINSTANCE, LPSTR, int) {
    { char exe[MAX_PATH]; GetModuleFileNameA(0, exe, MAX_PATH); char* s = strrchr(exe, '\\'); if (s) { *s = 0; SetCurrentDirectoryA(exe); } }
    int argc = 0; LPWSTR* argv = CommandLineToArgvW(GetCommandLineW(), &argc); std::string scenePath = "scenes\\sample.scn"; bool shots = false, play = false, explicitScene = false, freshScene = false;
    for (int i = 1; i < argc; i++) { std::wstring a = argv[i]; std::string s(a.begin(), a.end()); if (s == "--shots") shots = true; else if (s == "--play") play = true; else { scenePath = s; explicitScene = true; } }
    if (shots) { CreateDirectoryA("test_results", 0); g_log = fopen("test_results/log.txt", "w"); } else g_log = fopen("re_log.txt", "w");
    CoInitializeEx(0, COINIT_APARTMENTTHREADED); loadPixFont(12); g_E.init(); g_sfx.build();
    static const u8 SAMPLE[] = {
#include "sample_scn.inc"
    };
    // every new build starts a fresh copy of the default scene: scenes\scene<n+1>.scn (your older scenes stay as they are).
    // The same build keeps opening that scene after; scenes\build.txt remembers which build made which file.
    if (!shots && !explicitScene) {
        CreateDirectoryA("scenes", 0); const char* stamp = __DATE__ " " __TIME__; char last[128] = "", lastScene[MAX_PATH] = "";
        if (FILE* f = fopen("scenes\\build.txt", "rb")) { if (fgets(last, sizeof last, f)) { last[strcspn(last, "\r\n")] = 0; if (fgets(lastScene, sizeof lastScene, f)) lastScene[strcspn(lastScene, "\r\n")] = 0; } fclose(f); }
        bool have = false; if (lastScene[0]) { FILE* t = fopen(lastScene, "rb"); if (t) { have = true; fclose(t); } }
        if (strcmp(last, stamp) != 0 || !have) {
            int n = 0; WIN32_FIND_DATAA fd; HANDLE h = FindFirstFileA("scenes\\scene*.scn", &fd);
            if (h != INVALID_HANDLE_VALUE) { do { int k = atoi(fd.cFileName + 5); if (k > n) n = k; } while (FindNextFileA(h, &fd)); FindClose(h); }
            char nm[MAX_PATH]; snprintf(nm, sizeof nm, "scenes\\scene%d.scn", n + 1);
            if (FILE* f = fopen(nm, "wb")) { fwrite(SAMPLE, 1, sizeof SAMPLE, f); fclose(f); scenePath = nm; freshScene = true; }
            if (FILE* f = fopen("scenes\\build.txt", "wb")) { fprintf(f, "%s\n%s\n", stamp, scenePath.c_str()); fclose(f); }
        } else scenePath = lastScene;
    }
    if (!g_E.sc.load(scenePath) && scenePath == "scenes\\sample.scn") {   // run from a lone exe: write the built-in sample next to it
        CreateDirectoryA("scenes", 0); FILE* f = fopen("scenes\\sample.scn", "wb"); if (f) { fwrite(SAMPLE, 1, sizeof SAMPLE, f); fclose(f); } g_E.sc.load(scenePath);
    }
    if (g_E.sc.rooms.empty() && !g_E.sc.load(scenePath)) { if (shots) { LOG("cannot load %s", scenePath.c_str()); return 1; } fatal("Could not open the scene %s", scenePath.c_str()); }
    g_E.rebuild(); g_E.loadBgs(); g_G.E = &g_E; g_Ed.E = &g_E;
    if (!shots) borrowBakes();
    if (shots) { runShots(); if (g_log) fclose(g_log); return 0; }

    WNDCLASSA wc = {}; wc.lpfnWndProc = wndProc; wc.hInstance = hi; wc.hCursor = LoadCursor(0, IDC_ARROW); wc.lpszClassName = "re_wnd"; wc.hIcon = LoadIcon(0, IDI_APPLICATION); RegisterClassA(&wc);
    WNDCLASSA rc2 = wc; rc2.lpfnWndProc = roomProc; rc2.lpszClassName = "re_room"; RegisterClassA(&rc2);
    RECT wr = { 0, 0, 1400, 960 }; int sw = GetSystemMetrics(SM_CXSCREEN), shh = GetSystemMetrics(SM_CYSCREEN); if (shh < 1040 || sw < 1500) { wr.right = 1100; wr.bottom = 720; }
    AdjustWindowRect(&wr, WS_OVERLAPPEDWINDOW, FALSE); int ww = wr.right - wr.left, wh = wr.bottom - wr.top;
    g_hwnd = CreateWindowA("re_wnd", "re - PS1 scene maker", WS_OVERLAPPEDWINDOW | WS_VISIBLE, tmax(0, (sw - ww) / 2 - 150), tmax(0, (shh - wh) / 2 - 20), ww, wh, 0, 0, hi, 0);
    RECT rr = { 0, 0, 660, 640 }; AdjustWindowRect(&rr, WS_OVERLAPPEDWINDOW, FALSE);
    g_room = CreateWindowA("re_room", "re - room", WS_OVERLAPPEDWINDOW, tmin(sw - (int)(rr.right - rr.left), tmax(0, (sw - ww) / 2 - 150) + ww - 200), 60, rr.right - rr.left, rr.bottom - rr.top, 0, 0, hi, 0);
    DragAcceptFiles(g_hwnd, TRUE); g_P.init(g_hwnd, hi); g_Ed.opened();
    { std::string t = "re - PS1 scene maker - " + scenePath; SetWindowTextA(g_hwnd, t.c_str()); if (freshScene) g_Ed.say("new build: a fresh copy of the default scene -> " + scenePath); }
    { bool stale = false; for (int i = 0; i < (int)g_E.sc.cams.size(); i++) if (!g_E.fresh(i)) stale = true; if (stale) g_Ed.startBake(false, false); }   // first run: bake what is missing
    if (play) { g_quitOnEsc = true; startPlay(g_E.sc.spawnFloor, g_E.sc.spawn, g_E.sc.spawnYaw); }
    LARGE_INTEGER fq, t0, t1; QueryPerformanceFrequency(&fq); QueryPerformanceCounter(&t0); double acc = 0; std::string lastTitle;
    while (g_running) {
        MSG msg; while (PeekMessageA(&msg, 0, 0, 0, PM_REMOVE)) { if (msg.message == WM_QUIT) g_running = false; TranslateMessage(&msg); DispatchMessageA(&msg); } if (!g_running) break;
        QueryPerformanceCounter(&t1); float dt = (float)((t1.QuadPart - t0.QuadPart) / (double)fq.QuadPart); t0 = t1; dt = tmin(dt, .1f);
        RECT rc; GetClientRect(g_hwnd, &rc); int cw = tmax(1, (int)rc.right), ch = tmax(1, (int)rc.bottom);
        if (g_cv.w) { int s, ox, oy; g_P.placement(cw, ch, g_cv.w, g_cv.h, s, ox, oy); g_in.mx = (g_rawX - ox) / s; g_in.my = (g_rawY - oy) / s; }
        bool roomShow = g_mode == 0 && g_Ed.roomWin; if (roomShow != (IsWindowVisible(g_room) != 0)) ShowWindow(g_room, roomShow ? SW_SHOWNOACTIVATE : SW_HIDE);
        if (g_mode == 0) {
            if (IsIconic(g_hwnd)) { Sleep(30); continue; }
            g_Ed.frame(g_cv, cw, ch, dt);
            if (roomShow && !IsIconic(g_room)) { RECT r2; GetClientRect(g_room, &r2); g_Ed.roomView(g_rcv, tmax(1, (int)r2.right), tmax(1, (int)r2.bottom), dt); blitGdi(g_room, g_rcv); std::string t = g_Ed.roomTitle(); if (t != lastTitle) { SetWindowTextA(g_room, t.c_str()); lastTitle = t; } }
            if (g_Ed.wantPlay) { g_Ed.wantPlay = false; if (g_Ed.playFromMouse) startPlay(g_Ed.floor, g_Ed.playFrom, g_E.sc.spawnYaw); else startPlay(g_E.sc.spawnFloor, g_E.sc.spawn, g_E.sc.spawnYaw); }
        } else {
            // the game runs at 30 frames a second, like the original hardware games did
            acc += dt; if (acc < 1 / 30.0 - .002) { Sleep(1); goto pump; } acc = tmin(acc - 1 / 30.0, 1 / 30.0);
            if (hit(VK_ESCAPE)) { g_G.fpStop(); if (g_quitOnEsc) { g_running = false; break; } g_mode = 0; g_Ed.floor = g_G.floor; g_Ed.say("back in the editor"); }
            else { g_G.update(1 / 30.0f); g_G.render(g_cv); }
            if (hit(VK_F12)) { CreateDirectoryA("test_results", 0); char fn[128]; snprintf(fn, sizeof fn, "test_results/shot_%u.png", (unsigned)GetTickCount()); writePng(fn, g_cv.px.data(), g_cv.w, g_cv.h, 3); g_G.say("screenshot saved"); }
        }
        if (g_cv.w) g_P.present(g_cv.px.data(), g_cv.w, g_cv.h);
        memset(g_in.hit, 0, sizeof g_in.hit); g_in.wheel = 0; g_in.lbHit = g_in.rbHit = g_in.lbUp = false; g_in.chars.clear(); g_rin.lbHit = false;
        continue;
    pump:;
    }
    if (g_Ed.worker.joinable()) g_Ed.worker.join();
    if (g_log) fclose(g_log); return 0;
}
