// JOHNJOHN: MEATWORLD - a first-person open world made of meat. Chew it, craft it, grow creatures that work it for you.
// Raw C++17, Win32 and Vulkan; no libraries.
#include "game.h"

static FILE* g_log = 0; static HWND g_wnd = 0; static bool g_quiet = false;
void logf_(const char* fmt, ...) { char b[2048]; va_list a; va_start(a, fmt); vsnprintf(b, sizeof b, fmt, a); va_end(a); if (g_log) { fprintf(g_log, "%s\n", b); fflush(g_log); } }
void fatal(const char* fmt, ...) { char b[2048]; va_list a; va_start(a, fmt); vsnprintf(b, sizeof b, fmt, a); va_end(a); LOG("FATAL: %s", b); if (!g_quiet) MessageBoxA(g_wnd, b, "JOHNJOHN", MB_ICONERROR | MB_OK); ExitProcess(1); }

static Renderer g_r; static Audio g_a; static Input g_in; static Game* g_game = 0; static bool g_quit = false, g_focus = true, g_fullscreen = false; static WINDOWPLACEMENT g_wp = { sizeof g_wp };

static void capture(bool on) {
    if (on == g_in.captured) return; g_in.captured = on;
    if (on) { RECT r; GetClientRect(g_wnd, &r); POINT a = { r.left, r.top }, b = { r.right, r.bottom }; ClientToScreen(g_wnd, &a); ClientToScreen(g_wnd, &b); RECT c = { a.x, a.y, b.x, b.y }; ClipCursor(&c); while (ShowCursor(FALSE) >= 0) {} }
    else { ClipCursor(0); while (ShowCursor(TRUE) < 0) {} }
}
// While the pointer is hidden it stays inside the window. Checked every frame: Windows drops the lock whenever another window pops up.
static void keepPointer(HWND w, bool hidden) {
    static bool on = false; if (GetForegroundWindow() != w || IsIconic(w)) hidden = false; if (!hidden) { if (on) ClipCursor(0); on = false; return; }
    RECT r, c; GetClientRect(w, &r); MapWindowPoints(w, 0, (POINT*)&r, 2); if (!on || !GetClipCursor(&c) || !EqualRect(&c, &r)) ClipCursor(&r); on = true;
}
static void setFullscreen(bool on) {
    DWORD st = GetWindowLong(g_wnd, GWL_STYLE);
    if (on) { MONITORINFO mi = { sizeof mi }; if (GetWindowPlacement(g_wnd, &g_wp) && GetMonitorInfo(MonitorFromWindow(g_wnd, MONITOR_DEFAULTTOPRIMARY), &mi)) { SetWindowLong(g_wnd, GWL_STYLE, st & ~WS_OVERLAPPEDWINDOW); SetWindowPos(g_wnd, HWND_TOP, mi.rcMonitor.left, mi.rcMonitor.top, mi.rcMonitor.right - mi.rcMonitor.left, mi.rcMonitor.bottom - mi.rcMonitor.top, SWP_NOOWNERZORDER | SWP_FRAMECHANGED); } }
    else { SetWindowLong(g_wnd, GWL_STYLE, st | WS_OVERLAPPEDWINDOW); SetWindowPlacement(g_wnd, &g_wp); SetWindowPos(g_wnd, 0, 0, 0, 0, 0, SWP_NOMOVE | SWP_NOSIZE | SWP_NOZORDER | SWP_NOOWNERZORDER | SWP_FRAMECHANGED); }
    g_fullscreen = on; g_r.dirty = true; if (g_in.captured) { capture(false); capture(true); }
}

static LRESULT CALLBACK wndProc(HWND h, UINT m, WPARAM wp, LPARAM lp) {
    switch (m) {
    case WM_CLOSE: g_quit = true; return 0;
    case WM_SIZE: g_r.dirty = true; if (g_in.captured) { capture(false); capture(true); } return 0;
    case WM_ACTIVATE: g_focus = LOWORD(wp) != WA_INACTIVE; if (!g_focus) { capture(false); memset(g_in.key, 0, sizeof g_in.key); g_in.lmb = g_in.rmb = false; } return 0;
    case WM_INPUT: { RAWINPUT r; UINT n = sizeof r; if (GetRawInputData((HRAWINPUT)lp, RID_INPUT, &r, &n, sizeof(RAWINPUTHEADER)) != (UINT)-1 && r.header.dwType == RIM_TYPEMOUSE && g_in.captured) { g_in.mdx += (float)r.data.mouse.lLastX; g_in.mdy += (float)r.data.mouse.lLastY; } break; }
    case WM_KEYDOWN: case WM_SYSKEYDOWN: {
        int k = (int)wp & 255; if (!(lp & (1 << 30))) g_in.pressed[k] = true; g_in.key[k] = true;
        if (k == VK_ESCAPE) { if (g_game && g_game->craftOpen) g_game->craftOpen = false; else capture(false); }
        if (k == VK_RETURN && (GetKeyState(VK_MENU) & 0x8000)) setFullscreen(!g_fullscreen);
        if (k == VK_F11) setFullscreen(!g_fullscreen);
        if (m == WM_SYSKEYDOWN && k != VK_F4) return 0;
        break; }
    case WM_KEYUP: case WM_SYSKEYUP: g_in.key[(int)wp & 255] = false; return 0;
    case WM_LBUTTONDOWN: if (!g_in.captured && !(g_game && g_game->craftOpen)) { capture(true); return 0; } g_in.lmb = true; g_in.lmbHit = true; return 0;
    case WM_LBUTTONUP: g_in.lmb = false; return 0;
    case WM_RBUTTONDOWN: g_in.rmb = true; g_in.rmbHit = true; return 0;
    case WM_RBUTTONUP: g_in.rmb = false; return 0;
    case WM_MOUSEWHEEL: g_in.wheel += GET_WHEEL_DELTA_WPARAM(wp) / WHEEL_DELTA; return 0;
    case WM_MOUSEMOVE: g_in.mx = (float)(short)LOWORD(lp); g_in.my = (float)(short)HIWORD(lp); return 0;
    }
    return DefWindowProcA(h, m, wp, lp);
}

static char g_dir[MAX_PATH];
static void renderNow(const char* shotName) {
    float W = 1280, H = 720;
    Cam c = g_game->camera(W, H);
    g_game->draw(c); g_game->hud(W, H);
    if (shotName) { char d[MAX_PATH]; snprintf(d, sizeof d, "%sshots", g_dir); CreateDirectoryA(d, 0); snprintf(g_r.shotPath, sizeof g_r.shotPath, "%sshots\\%s", g_dir, shotName); }
    g_r.frame(c, g_game->env(), g_game->drawList, g_game->dyn, g_game->dynLiq, g_game->ui);
}
static void pump() { MSG msg; while (PeekMessageA(&msg, 0, 0, 0, PM_REMOVE)) { TranslateMessage(&msg); DispatchMessageA(&msg); } }
static void sim(float secs, int every) { int n = (int)(secs * 30); for (int i = 0; i < n; i++) { pump(); g_game->update(1.0f / 30); if (i % every == 0 || i == n - 1) renderNow(0); g_in.endFrame(); } }
static void lookAt(vec3 target) { vec3 d = target - g_game->eye(); g_game->yaw = atan2f(d.x, -d.z); g_game->pitch = asinf(clampf(d.y / tmax(len(d), 1e-4f), -1, 1)); }
static void teleport(vec3 p, bool fly) { Game& g = *g_game; g.pos = p; g.vel = V(0, 0, 0); g.fly = fly; g.streamChunks(true); g.unstick(); g.toasts.clear(); }

// --shots: a fixed tour of the world rendered into shots\*.png, then quit. Nothing is saved and no window is shown.
// Plain --shots runs parts 1-4 as separate processes side by side, then part 5 (the speed test) on its own, and gathers their logs.
static int shotsParent(const char* exePath) {
    CreateDirectoryA("shots", 0); WIN32_FIND_DATAA fd; HANDLE h = FindFirstFileA("shots\\*.png", &fd);   // last tour's pictures (never the player's own shot_*.png)
    if (h != INVALID_HANDLE_VALUE) { do { if (fd.cFileName[0] >= '0' && fd.cFileName[0] <= '9') { char p[MAX_PATH]; snprintf(p, sizeof p, "shots\\%s", fd.cFileName); DeleteFileA(p); } } while (FindNextFileA(h, &fd)); FindClose(h); }
    int bad = 0; HANDLE ps[11] = { 0 };
    auto launch = [&](int i) { char c[MAX_PATH + 32]; snprintf(c, sizeof c, "\"%s\" --shots%d", exePath, i); STARTUPINFOA si = { sizeof si }; PROCESS_INFORMATION pi; if (CreateProcessA(0, c, 0, 0, FALSE, 0, 0, 0, &si, &pi)) { CloseHandle(pi.hThread); ps[i] = pi.hProcess; } };
    auto finish = [&](int i) { DWORD code = 99; if (ps[i]) { WaitForSingleObject(ps[i], 120000); GetExitCodeProcess(ps[i], &code); CloseHandle(ps[i]); } LOG("-- part %d, exit code %u", i, (unsigned)code); if (code) bad++;
        char p[64], b[1024]; snprintf(p, sizeof p, "shots\\part%d.log", i); FILE* f = fopen(p, "r"); if (f) { while (fgets(b, sizeof b, f)) { b[strcspn(b, "\n")] = 0; LOG("%s", b); if (strstr(b, "FAILED")) bad++; } fclose(f); } };
    for (int i = 1; i <= 10; i++) if (i != 5) launch(i); for (int i = 1; i <= 10; i++) if (i != 5) finish(i); launch(5); finish(5);
    static const char* want[] = { "1_world", "2_gut", "3_tumor", "4_bone", "5_fever", "6_eye", "7_ribcage", "8_farm", "9_creatures", "10_craft", "11_gullet", "12_gob", "13_dragger", "14_kill", "14b_after", "15_puke", "16_help", "17_swallowed", "18_depths", "19_mother", "20_hatchlings", "21_great_eye", "22_eye_burst", "23_colossus", "24_arm", "25_boil", "26_choir", "27_husk", "28_arms", "29_strung", "30_change", "31_birth", "32_house", "33_family", "34_behind", "35_sky", "36_heap", "37_blink", "37b_lids", "38_anatomy", "39_organs", "40_monsters", "41_grown" };
    for (auto n : want) { char p[64]; snprintf(p, sizeof p, "shots\\%s.png", n); if (GetFileAttributesA(p) == INVALID_FILE_ATTRIBUTES) { LOG("MISSING %s", p); bad++; } }
    LOG("tour: %d problems", bad); return bad ? 1 : 0;
}
static void runShots(int part) {
    Game& g = *g_game; World& w = g.w; vec3 S = g.pos; int sx = ifloor(S.x), sz = ifloor(S.z);
    g_in.captured = true; g_in.mx = g_in.my = -1000;
    auto findBiome = [&](int b, vec3& out) { for (int r = 0; r < 2400; r += 8) for (int k = 0; k < 16; k++) { float a = k * PI / 8; int x = sx + (int)(cosf(a) * r), z = sz + (int)(sinf(a) * r);
        if (biomeAt(x, z) != b) continue; bool deep = true; for (int j = 0; j < 8; j++) if (biomeAt(x + (int)(cosf(j * 0.785f) * 20), z + (int)(sinf(j * 0.785f) * 20)) != b) deep = false; if (!deep) continue; out = V(x + 0.5f, terrainHeight(x, z) + 0.2f, z + 0.5f); return true; } return false; };
    auto quiet = [&]() { g.mobs.clear(); g.parts.clear(); g.toasts.clear(); g.spawnT = 1e9f; };
    // 1: the skinlands from above
    if (part == 1) {
    quiet(); g.yaw = 0.35f; g.pitch = -0.30f; teleport(S + V(0, 20, 16), true); sim(0.6f, 6); quiet(); renderNow("1_world.png");
    // 2: the gut marsh, 3: the tumor fields, 4: the bone wastes
    { const char* nm[4] = { 0, "2_gut.png", "3_tumor.png", "4_bone.png" }; int order[3] = { B_GUT, B_TUMOR, B_BONE };
      for (int b : order) { vec3 p; if (!findBiome(b, p)) { LOG("shots: no biome %d", b); continue; }
        g.yaw = 0.9f; g.pitch = -0.22f; teleport(p + V(0, 5, 0), true); g.pos.y = tmax(g.pos.y, (float)SEA + 4); quiet(); sim(1.5f, 5); g.toasts.clear(); g.biomeT = 0; renderNow(nm[b == B_GUT ? 1 : (b == B_TUMOR ? 2 : 3)]); } }
    }
    if (part == 2) {
    teleport(S, false); quiet(); sim(0.3f, 9);
    // 5: a fever, a maw and its ticks
    { g.feverClock = 340; g.fever = 1; g.feverOn = true; g.rainLeft = 60; g.rainAmt = 1; g.inv[I_SPEAR] = 1; g.hp = 46;
      vec3 f = V(sinf(0.4f), 0, -cosf(0.4f)); vec3 mp = S + f * 6.0f; mp.y = g.groundAt(mp.x, mp.z, CH - 3);
      teleport(S, false); quiet(); g.yaw = 0.4f; g.pitch = -0.05f;
      g.spawnMobAt(M_MAW, mp); for (int i = 0; i < 4; i++) { vec3 tp = S + f * (3.5f + i * 0.7f) + V(cosf(0.4f), 0, sinf(0.4f)) * (i - 1.5f) * 1.3f; tp.y = g.groundAt(tp.x, tp.z, CH - 3); g.spawnMobAt(M_TICK, tp); }
      g.spawnT = 1e9f; sim(0.7f, 3); g.fly = true; vec3 mw = g.mobs.empty() ? mp : g.mobs[0].p, away = norm(V(g.pos.x - mw.x, 0, g.pos.z - mw.z)); g.pos = mw + away * 3.4f + V(0, 0.3f, 0); g.vel = V(0, 0, 0); g.unstick(); lookAt(mw + V(0, 1.0f, 0)); g.weaponShowT = 1; g.toasts.clear(); g.biomeT = 0; sim(0.05f, 1);
      g.toast(0xff6060ff, "THE WORLD HAS A FEVER. Its heart races. Things crawl out of it."); renderNow("5_fever.png");
      g.feverClock = 0; g.fever = 0; g.feverOn = false; g.rainLeft = 0; g.rainAmt = 0; g.rainNext = 1e9f; g.hp = 100; g.dead = false; quiet(); }
    // 6: an eye in the ground, from up close
    { int best = -1; vec3 eyeB = S; for (int r = 2; r < 60 && best < 0; r++) for (int dz = -r; dz <= r && best < 0; dz++) for (int dx = -r; dx <= r; dx++) { if (abs(dx) != r && abs(dz) != r) continue; int x = sx + dx, z = sz + dz; int y = w.topSolid(x, z, true); if (y > 0 && w.get(x, y, z) == EYE) { best = 1; eyeB = V(x + 0.5f, y + 0.5f, z + 0.5f); break; } }
      vec3 p = eyeB + V(2.6f, 0, 1.6f); p.y = g.groundAt(p.x, p.z, CH - 3); teleport(p, true); g.pos.y += 0.3f; lookAt(eyeB); g.streamChunks(true); quiet(); sim(0.5f, 5); renderNow("6_eye.png"); }
    // 7: a ribcage
    { int rx0 = ifloor(S.x / 112.0f), rz0 = ifloor(S.z / 112.0f); RibCage best = {}; float bd = 1e9f;
      for (int rz = rz0 - 4; rz <= rz0 + 4; rz++) for (int rx = rx0 - 4; rx <= rx0 + 4; rx++) { RibCage rc = ribcageFor(rx, rz); if (!rc.on) continue; float d = fabsf((float)rc.x0 - S.x) + fabsf((float)rc.z0 - S.z); if (d < bd) { bd = d; best = rc; } }
      if (best.on) { vec3 a = V((float)best.x0, (float)best.base + best.rad * 0.6f, (float)best.z0), dir = best.alongX ? V(1, 0, 0) : V(0, 0, 1), side = best.alongX ? V(0, 0, 1) : V(1, 0, 0);
          vec3 p = a - dir * 9.0f + side * 5.0f + V(0, 1.5f, 0.0f); teleport(p, true); lookAt(a + dir * (best.len * 0.5f) + V(0, -2, 0)); g.streamChunks(true); quiet(); sim(0.5f, 5); renderNow("7_ribcage.png"); } }
    }
    if (part == 3) {
    // 11: down a Gullet, 12: a Gob, 13: a Dragger, 14: the mess it leaves, 15: bringing it all back up
    { Gullet b = {}; float bd = 1e9f; int gx = ifloor(S.x / 144), gz = ifloor(S.z / 144); for (int z = gz - 4; z <= gz + 4; z++) for (int x = gx - 4; x <= gx + 4; x++) { Gullet q = gulletFor(x, z); float d = fabsf(q.x - S.x) + fabsf(q.z - S.z); if (q.on && d < bd) { bd = d; b = q; } }
      if (b.on) { teleport(V(b.x - b.r - 0.5f, b.top + 4.5f, b.z + 0.5f), true); lookAt(V(b.x + 1.0f, b.top - 6.0f, b.z + 0.5f)); quiet(); sim(0.5f, 5); renderNow("11_gullet.png"); } }
    { bool got = false; for (int r = 2; r < 140 && !got; r++) for (int dz = -r; dz <= r && !got; dz++) for (int dx = -r; dx <= r; dx++) { if (abs(dx) != r && abs(dz) != r) continue; int x = sx + dx, z = sz + dz; w.need(x >> 4, z >> 4); int y = w.topSolid(x, z, true); if (y < 1 || w.get(x, y, z) != GOB) continue;
        got = true; vec3 q = V(x + 0.5f, y + 1.0f, z + 0.5f); teleport(q + V(1.3f, 0.4f, 1.3f), true); g.inv[LIVER] = 1; g.selType = LIVER; lookAt(q); quiet(); sim(0.4f, 4); renderNow("12_gob.png"); g.inv[LIVER] = 0; break; } }
    { vec3 F = S; bool got = false;   // a flat bit of ground, 7 x 7
      for (int r = 0; r < 90 && !got; r++) for (int dz = -r; dz <= r && !got; dz++) for (int dx = -r; dx <= r; dx++) { if (abs(dx) != r && abs(dz) != r) continue; int x = sx + dx, z = sz + dz; bool ok = true; int y0 = -1;
          for (int j = -3; j <= 3 && ok; j++) for (int i = -3; i <= 3; i++) { w.need((x + i) >> 4, (z + j) >> 4); int y = w.topSolid(x + i, z + j, true), b = y > 0 ? w.get(x + i, y, z + j) : AIR; if (y0 < 0) y0 = y; if (y != y0 || y <= SEA || (b != SKIN && b != FLESH) || w.get(x + i, y + 1, z + j) != AIR) { ok = false; break; } }
          if (ok) { got = true; F = V(x + 0.5f, y0 + 1.0f, z + 0.5f); break; } }
      if (!got) LOG("shots: no flat ground");
      teleport(F + V(0, 0, 3), false); quiet(); g.yaw = 0; g.pitch = 0; g.inv[I_SPEAR] = 1; g.spawnMobAt(M_DRAGGER, F + V(0, 0, -2.2f)); sim(1.1f, 5);
      vec3 q = g.mobs.empty() ? F : g.mobs[0].p; g.fly = true; g.vel = V(0, 0, 0); g.pos = q + V(1.1f, 1.05f - (g.eye().y - g.pos.y), 1.75f); lookAt(q + V(0, 0.35f, 0)); g.streamChunks(true); g.hp = 100; g.blots.clear(); g.hurtT = 0; renderNow("13_dragger.png"); g.pos = F + V(0.6f, 0.4f, 2.6f); lookAt(q);
      if (!g.mobs.empty()) { g.hitMob(g.mobs[0], 200, g.pos); sim(0.35f, 3); renderNow("14_kill.png"); sim(2.5f, 5); g.blots.clear(); renderNow("14b_after.png"); }
      g.food = 90; g.startPuke(); sim(0.8f, 3); renderNow("15_puke.png"); sim(1.0f, 10); g.sick = 0; g.food = 100; g.hp = 100; g.blots.clear(); }
    }
    if (part == 6) {   // 17: down the throat on foot, 18-20: the Depths, the Mother and her young, and back up the rope
      Gullet b = {}; float bd = 1e9f; int gx = ifloor(S.x / 144), gz = ifloor(S.z / 144); for (int z = gz - 4; z <= gz + 4; z++) for (int x = gx - 4; x <= gx + 4; x++) { Gullet q = gulletFor(x, z); float d = fabsf(q.x - S.x) + fabsf(q.z - S.z); if (q.on && d < bd) { bd = d; b = q; } }
      if (!b.on) { LOG("FAILED: no gullet"); return; }
      teleport(V(b.x + 0.5f, (float)b.top, b.z + 0.5f), false); quiet(); g.pos = V(b.x + 0.5f, (float)b.top, b.z + 0.5f); g.hp = 100; g.pitch = -1.0f; float left = (float)b.top - 28; bool shot = false; int n = 0;
      for (; n < 600 && !(g.onGround && g.pos.y < 21) && !g.inLiquid; n++) { sim(1 / 30.0f + 0.001f, 1); if (!shot && g.pos.y < 24 + left * 0.4f) { shot = true; g.blots.clear(); g.toasts.clear(); renderNow("17_swallowed.png"); } }
      LOG("swallow test: %s (landed at y %.1f after %.1f s, health %.0f, swallowed %d)", g.pos.y < 21 && g.hp > 90 && g.stSwallowed == 1 ? "ok" : "FAILED", g.pos.y, n / 30.0f, g.hp, g.stSwallowed);
      int nx, nz; nestFor(b, nx, nz); float dx = (float)(b.x - nx), dz = (float)(b.z - nz), l = sqrtf(dx * dx + dz * dz); vec3 nest = V(nx + 0.5f, 7, nz + 0.5f), dir = V(dx / l, 0, dz / l);
      g.spawnT = 1e9f; g.fly = true; g.pos = V(b.x + 0.5f, 10, b.z + 0.5f) - dir * 2.0f; g.vel = V(0, 0, 0); g.yaw = atan2f(dir.x, -dir.z) + 0.9f; g.pitch = -0.1f; g.streamChunks(true); g.deep = 1; sim(0.4f, 4); g.blots.clear(); g.toasts.clear(); g.biomeT = 0; g.swallow = 0; renderNow("18_depths.png");
      g.pos = nest + dir * 8.5f + V(0, 1.4f, 0); g.vel = V(0, 0, 0); lookAt(nest + V(0, 2.2f, 0)); sim(2.4f, 6); lookAt(nest + V(0, 2.2f, 0)); Mob* mo = 0; for (auto& m : g.mobs) if (m.type == M_MOTHER) mo = &m; if (!mo) LOG("FAILED: no Mother in the nest"); g.hp = 100; g.hurtT = 0; g.blots.clear(); g.toasts.clear(); g.shake = 0; g.biomeT = 0; g.dead = false; renderNow("19_mother.png");
      if (mo) { g.hatch(nest + dir * 6.0f + V(-dir.z, 0.5f, dir.x) * 1.0f); g.hatch(nest + dir * 5.6f + V(dir.z, 0.5f, -dir.x) * 1.2f); sim(0.5f, 3); g.pos = nest + dir * 8.2f + V(0, 0.2f, 0); g.hp = 100; g.dead = false; g.hurtT = 0; g.shake = 0; g.blots.clear(); g.toasts.clear(); lookAt(nest + dir * 5.6f + V(0, 0.5f, 0)); renderNow("20_hatchlings.png");
        for (int k = 0; k < 40 && !g.stKills[M_MOTHER]; k++) { for (size_t i = 0; i < g.mobs.size(); i++) if (g.mobs[i].type == M_MOTHER && g.mobs[i].alive) { g.hitMob(g.mobs[i], 20, g.pos); break; } } sim(2.0f, 6); g.nearT = 0; sim(1.2f, 9); bool again = false; for (auto& m : g.mobs) if (m.type == M_MOTHER) again = true; LOG("mother test: %s", g.stKills[M_MOTHER] == 1 && !again ? "ok" : "FAILED"); }
      quiet(); g.hp = 100; g.food = 100; g.sick = 0; g.dead = false; g.fly = false; g.pos = V(b.x + (int)b.r - 1 + 0.5f, 8, b.z + 0.5f); g.vel = V(0, 0, 0); g.unstick(); g_in.key[VK_SPACE] = true; float top = 0; for (n = 0; n < 900 && top < b.top + 0.5f; n++) { sim(1 / 30.0f + 0.001f, 30); top = tmax(top, g.pos.y); } g.yaw = PI * 0.5f; g_in.key['W'] = true; sim(1.6f, 48); g_in.key['W'] = g_in.key[VK_SPACE] = false; sim(0.8f, 24); bool out = g.pos.x > b.x + b.r && g.pos.y > b.top - 1.5f; LOG("climb test: %s (reached y %.1f, the lip is at %d, walked off to %.1f from the middle at y %.1f)", top >= b.top + 0.5f && out ? "ok" : "FAILED", top, b.top, g.pos.x - b.x, g.pos.y); return; }
    if (part == 7) {   // 21, 22: a Great Eye, before and after, 23: the Colossus, 24: your arm, 25: a boil going off
      GreatEye e = {}; float bd = 1e9f; int gx = ifloor(S.x / 128), gz = ifloor(S.z / 128); for (int z = gz - 4; z <= gz + 4; z++) for (int x = gx - 4; x <= gx + 4; x++) { GreatEye q = greatEyeFor(x, z); float d = fabsf(q.x - S.x) + fabsf(q.z - S.z); if (q.on && d < bd) { bd = d; e = q; } }
      if (!e.on) { LOG("FAILED: no Great Eye"); return; }
      vec3 c = V(e.x + 0.5f, e.y + 0.5f, e.z + 0.5f); teleport(c + V(9.5f, 3.4f, 7.0f), true); g.nearT = 0; quiet(); lookAt(c + V(0, 1.6f, 0)); sim(0.6f, 5); lookAt(c + V(0, 1.6f, 0)); g.toasts.clear(); g.biomeT = 0; renderNow("21_great_eye.png");
      int ei = -1; for (size_t i = 0; i < g.eyesNear.size(); i++) if (g.eyesNear[i].e.x == e.x && g.eyesNear[i].e.z == e.z) ei = (int)i; if (ei < 0) LOG("FAILED: the Great Eye is not there");
      else { g.hitEye(ei, 45, c + norm(g.eye() - c) * EYE_R); g.hitEye(ei, 60, c + norm(g.eye() - c) * EYE_R); sim(0.35f, 2); g.blots.clear(); g.toasts.clear(); g.shake = 0; renderNow("22_eye_burst.png"); g.nearT = 0; sim(1.2f, 9); bool there = false; for (auto& q : g.eyesNear) if (q.e.x == e.x && q.e.z == e.z) there = true; LOG("eye test: %s", g.stEyes == 1 && !there ? "ok" : "FAILED"); }
      g.blots.clear(); teleport(S + V(0, 5, 0), true); quiet(); float yw = 0.6f; vec3 f = V(sinf(yw), 0, -cosf(yw)); g.placeColossus(S + f * 44, yw + 2.75f); sim(1.2f, 9); lookAt(V(g.col.p.x, g.col.gy + 19, g.col.p.z)); g.streamChunks(true); g.toasts.clear(); g.shake = 0; g.blots.clear(); g.biomeT = 0; g.sick = 0; renderNow("23_colossus.png");
      vec3 cp = g.col.p; sim(6.0f, 20); LOG("colossus test: %s (walked %.1f)", len(V(g.col.p.x - cp.x, 0, g.col.p.z - cp.z)) > 15 ? "ok" : "FAILED", len(V(g.col.p.x - cp.x, 0, g.col.p.z - cp.z))); g.col.on = false;
      teleport(S, false); quiet(); g.yaw = 0.6f; g.pitch = -0.25f; float gr[6] = { 0.9f, 0.5f, 1.0f, 0.75f, 0.35f, 0.85f }; memcpy(g.grow, gr, sizeof gr); g.shake = 0; g_in.pressed['G'] = true; sim(0.55f, 4); g.toasts.clear(); renderNow("24_arm.png"); sim(1.5f, 6); LOG("squeeze test: %s", g.stSqueezed == 1 && g.grow[2] <= 0 ? "ok" : "FAILED"); memset(g.grow, 0, sizeof g.grow);
      int bx = sx + 2, bz = sz - 4, by = (int)g.groundAt(bx + 0.5f, bz + 0.5f, CH - 3); for (int i = 0; i < 3; i++) { int qx = bx - i * 2, qz = bz - (i & 1), qy = (int)g.groundAt(qx + 0.5f, qz + 0.5f, CH - 3); w.set(qx, qy, qz, i == 1 ? EGG : BOIL); } g.streamChunks(true); g.fly = true; g.pos.y += 0.6f; lookAt(V(bx - 1.5f, by + 0.6f, (float)bz)); g.blots.clear(); g.breakBlock(bx, by, bz, false); sim(0.22f, 1); g.blots.clear(); g.toasts.clear(); g.shake = 0; renderNow("25_boil.png"); return; }
    if (part == 8) {   // 26: the Choir, 27: the one with your face, 28: arms, 29: the Strung, 30: the Change, 31: being born
      auto clean = [&]() { g.toasts.clear(); g.blots.clear(); g.shake = 0; g.biomeT = 0; g.hurtT = 0; g.hp = 100; g.sick = 0; };
      Choir c = {}; float bd = 1e9f; int gx = ifloor(S.x / 160), gz = ifloor(S.z / 160); for (int z = gz - 5; z <= gz + 5; z++) for (int x = gx - 5; x <= gx + 5; x++) { Choir q = choirFor(x, z); float d = fabsf(q.x - S.x) + fabsf(q.z - S.z); if (q.on && d < bd) { bd = d; c = q; } }
      if (!c.on) LOG("FAILED: no Choir");
      else { vec3 m = V(c.x + 0.5f, (float)c.y, c.z + 0.5f); teleport(m + V(3.2f, 1.2f, 0), true); quiet(); g.nearT = 0; lookAt(m + V(-8, 3.2f, -3)); sim(0.8f, 6); clean(); renderNow("26_choir.png"); teleport(m, false); g.unstick(); g.nearT = 0; float ch = g.changeAmt; sim(12.5f, 60); LOG("choir test: %s (change %.0f to %.0f, floor %d, you at y %.1f)", g.stChoir == 1 && g.changeAmt >= ch + 32 && w.get(c.x, 2, c.z) == GOB ? "ok" : "FAILED", ch, g.changeAmt, c.y, g.pos.y); quiet(); clean();
        // the bowl's floor is flat and open: the husk is tried out here
        teleport(m + V(2.6f, 0.1f, 0), false); quiet(); g.spawnMobAt(M_HUSK, m + V(-1.6f, 0.1f, 0)); lookAt(m + V(-1.6f, 1.6f, 0)); sim(0.4f, 4); vec3 h0 = g.mobs[0].p; sim(1.0f, 10); float still = len(g.mobs[0].p - h0); clean(); { vec3 q = g.pos; g.inv[HEART] = 0; g.fly = true; g.pos = g.mobs[0].p + V(1.75f, -0.12f, 0.3f); lookAt(g.mobs[0].p + V(0, 1.62f, 0)); renderNow("27_husk.png"); g.pos = q; g.fly = false; lookAt(g.mobs[0].p + V(0, 1.55f, 0)); } g.yaw += PI; float d0 = len(g.mobs[0].p - g.pos); sim(0.35f, 5); float d1 = g.mobs.empty() ? 99 : len(g.mobs[0].p - g.pos); sim(1.5f, 9); LOG("husk test: %s (moved %.2f while watched; %.1f away, then %.1f when you turned round; health %.0f)", still < 0.1f && d1 < d0 - 0.8f && g.hp < 90 ? "ok" : "FAILED", still, d0, d1, g.hp); g.dead = false; quiet(); clean(); }
      g.changeAmt = 0; bool got = false;   // the nearest field of arms
      for (int r = 0; r < 700 && !got; r += 4) for (int k = 0; k < 24 && !got; k++) { int x = sx + (int)(cosf(k * PI / 12) * r), z = sz + (int)(sinf(k * PI / 12) * r); if (biomeAt(x, z) != B_SKIN || noise2(x * 0.045f, z * 0.045f, g_seed + 82) < 0.62f || terrainHeight(x, z) < SEA + 3) continue; int n = 0; for (int j = -4; j <= 4; j++) for (int i = -4; i <= 4; i++) { w.need((x + i) >> 4, (z + j) >> 4); int h = (int)terrainHeight(x + i, z + j); if (w.get(x + i, h, z + j) == ARM) n++; } if (n < 16) continue;
          got = true; int ax = x, az = z; for (int q = 0; q < 81; q++) { int i = x + q % 9 - 4, j = z + q / 9 - 4; if (w.get(i, (int)terrainHeight(i, j), j) == ARM) { ax = i; az = j; } } vec3 p = V(ax + 0.5f, terrainHeight(ax, az) + 0.3f, az + 0.5f); vec3 mid = V(x + 0.5f, terrainHeight(x, z), z + 0.5f); teleport(mid + V(3.4f, 0.2f, 3.4f), true); quiet(); g.pos.y = terrainHeight(ifloor(g.pos.x), ifloor(g.pos.z)) + 0.3f; lookAt(mid + V(0, 0.7f, 0)); sim(0.3f, 3); clean(); renderNow("28_arms.png");
          teleport(p, false); quiet(); g.yaw = 0.8f; g.pitch = -0.35f; sim(0.4f, 4); int gn = g.grabN; g.hp = 100; g.food = 50; float hp0 = g.hp; sim(1.6f, 16); vec3 p0 = g.pos; g_in.key['W'] = true; sim(1.0f, 10); g_in.key['W'] = false; LOG("arms test: %s (%d holding, walked %.1f in a second, health %.0f)", gn > 0 && len(V(g.pos.x - p0.x, 0, g.pos.z - p0.z)) < 4.4f && g.hp < hp0 ? "ok" : "FAILED", gn, len(V(g.pos.x - p0.x, 0, g.pos.z - p0.z)), g.hp); }
      if (!got) LOG("FAILED: no field of arms");
      got = false; for (int r = 0; r < 14 && !got; r++) for (int cz = -r; cz <= r && !got; cz++) for (int cx = -r; cx <= r && !got; cx++) { if (abs(cx) != r && abs(cz) != r) continue; Chunk* k = w.need((sx >> 4) + cx, (sz >> 4) + cz); for (int y = 20; y > 6 && !got; y--) for (int z = 2; z < 14 && !got; z++) for (int x = 2; x < 14; x++) { if (k->at(x, y, z) != HUNG || k->at(x, y + 1, z) == HUNG) continue; int wx = k->cx * 16 + x, wz = k->cz * 16 + z; vec3 b = V(wx + 0.5f, (float)y, wz + 0.5f), best = b; bool ok = false;
          for (int a = 0; a < 16 && !ok; a++) { best = b + V(cosf(a * PI / 8) * 3.1f, -2.1f, sinf(a * PI / 8) * 3.1f); if (g.los(best, b - V(0, 1, 0)) && !isSolid(w.get(ifloor(best.x), ifloor(best.y), ifloor(best.z)))) ok = true; } if (!ok) continue;
          got = true; g.pos = best; teleport(best - V(0, 1.62f, 0), true); g.pos = best - V(0, 1.62f, 0); quiet(); g.deep = 1; sim(0.5f, 5); g.pos = best - V(0, 1.62f, 0); lookAt(b - V(0, 1.1f, 0)); clean(); g.streamChunks(true); quiet(); int hit[3], pre[3]; bool aim = w.raycast(g.eye(), dirFrom(g.yaw, g.pitch), 6, hit, pre) && w.get(hit[0], hit[1], hit[2]) == HUNG; memcpy(g.tgt, hit, sizeof hit); g.haveTarget = aim; renderNow("29_strung.png"); if (!aim) LOG("FAILED: can't aim at one of the Strung"); else g.breakBlock(hit[0], hit[1], hit[2], true); sim(0.3f, 3); LOG("strung test: %s", g.stStrung == 1 && w.get(wx, y, wz) != HUNG && w.get(wx, y - 2, wz) != HUNG ? "ok" : "FAILED"); break; } }
      if (!got) LOG("FAILED: none of the Strung");
      teleport(S, false); quiet(); g.deep = 0; g.yaw = 0.6f; g.pitch = 0.05f; g.addChange(90); sim(1.0f, 10); clean(); renderNow("30_change.png"); LOG("change test: %s", g.stage() == 3 && g.weaponDmg() > 11 ? "ok" : "FAILED");
      g.birth = 1; sim(0.3f, 3); for (int i = 0; i < 3; i++) { g_in.lmbHit = true; sim(0.3f, 3); } clean(); g.toasts.clear(); renderNow("31_birth.png"); for (int i = 0; i < 6; i++) { g_in.lmbHit = true; sim(0.2f, 3); } LOG("birth test: %s", g.birth == 0 ? "ok" : "FAILED"); return; }
    if (part == 10) {   // 38-41: the models on their own: parts of people, organs, the things that hunt you, the things you grow
        teleport(S + V(0, 60, 0), true); quiet(); g.pitch = -0.12f; const char* nm[] = { "38_anatomy.png", "39_organs.png", "40_monsters.png", "41_grown.png" }; for (int i = 0; i < 4; i++) { g.gallery = i; renderNow(nm[i]); LOG("gallery %d: %s, %d vertices", i, g.dyn.empty() ? "FAILED" : "ok", (int)g.dyn.size()); } return; }
    if (part == 9) {   // 32: the house, 33: the family, 34: one of them behind you, 35: the eye in the sky, 36: the Heap, 37: what you see when you blink
      auto clean = [&]() { g.toasts.clear(); g.blots.clear(); g.shake = 0; g.biomeT = 0; g.hurtT = 0; g.hp = 100; g.sick = 0; };
      Dinner c = {}, c2 = {}; float bd = 1e9f; int gx = ifloor(S.x / 176), gz = ifloor(S.z / 176); for (int z = gz - 4; z <= gz + 4; z++) for (int x = gx - 4; x <= gx + 4; x++) { Dinner q = dinnerFor(x, z); float d = fabsf(q.x - S.x) + fabsf(q.z - S.z); if (q.on && d < bd) { bd = d; c2 = c; c = q; } else if (q.on && !c2.on) c2 = q; }
      if (!c.on || !c2.on) LOG("FAILED: no Dinner");
      else { vec3 m = V(c.x + 0.5f, c.y + 1.0f, c.z + 0.5f); teleport(m + V(13, 2.5f, 6), true); quiet(); g.pos = m + V(13, 2.5f, 6); g.dineT = 0; lookAt(m + V(2, 1.5f, 0)); sim(0.6f, 5); clean(); renderNow("32_house.png");
        teleport(m + V(3.2f, 0.05f, 0), false); quiet(); g.pos = m + V(3.2f, 0.05f, 0); g.dineT = 0; lookAt(m + V(-1.2f, 1.25f, 0)); sim(1.0f, 10); clean(); renderNow("33_family.png");
        auto bite = [&]() { g_in.pressed['E'] = true; sim(0.1f, 2); g_in.pressed['E'] = false; sim(1.4f, 10); }; bite(); bite(); sim(3.0f, 20); int up = g.tables.empty() ? -9 : g.tables[0].up; vec3 q0 = g.pos; clean(); g.fly = true; g.pos = m + V(2.6f, 0.0f, 0.0f); lookAt(m + V(5.0f, 1.2f, 0.1f)); renderNow("34_behind.png"); g.pos = q0; g.fly = false; lookAt(m + V(-1.2f, 1.25f, 0));
        for (int i = 0; i < 3; i++) bite(); LOG("dinner test: %s (finished %d, visitor %d, change %.0f)", g.stDinner == 1 && up == 2 && g.changeAmt >= 20 && w.get(c.x, 2, c.z) == GOB ? "ok" : "FAILED", g.stDinner, up, g.changeAmt);
        m = V(c2.x + 0.5f, c2.y + 1.0f, c2.z + 0.5f); teleport(m + V(3.2f, 0.05f, 0), false); quiet(); g.pos = m + V(3.2f, 0.05f, 0); g.dineT = 0; sim(0.6f, 6); vec3 p; float yw; if (!g.tables.empty()) { for (auto& t : g.tables) if (t.d.x == c2.x) g.member(t, 4, p, yw); lookAt(p + V(0, 1.35f, 0)); g_in.lmbHit = true; g.updateDinner(0.01f); g_in.lmbHit = false; } int hs = 0; for (auto& o : g.mobs) if (o.type == M_HUSK) hs++; LOG("bad manners test: %s (%d stood up)", hs == 3 && g.stDinner == 1 ? "ok" : "FAILED", hs); }
      // the eye: hold still once, then walk
      teleport(S, false); quiet(); clean(); g.changeAmt = 0; sim(0.3f, 3); g.feverClock = 341.5f; g.fever = 1; g.yaw = atan2f(0.35f, 0.75f); g.pitch = 0.42f; float h0 = g.hp; sim(5.0f, 40); quiet(); g.toasts.clear(); renderNow("35_sky.png"); sim(5.0f, 40); int still = g.stSky; bool saw0 = g.skyFail; sim(7.0f, 30); quiet(); g.hp = 100; g_in.key['W'] = true; bool saw = false; for (int i = 0; i < 40 && !saw; i++) { sim(0.2f, 3); saw = g.skyFail; } g_in.key['W'] = false; LOG("sky test: %s (unseen when still %d, seen when walking %d, health %.0f then %.0f)", still == 1 && !saw0 && saw && g.hp < 95 ? "ok" : "FAILED", still, saw, h0, g.hp);
      g.feverClock = 0; g.fever = 0; g.feverOn = false; g.skyOpen = 0; g.rainLeft = g.rainAmt = 0; g.rainNext = 1e9f; g.dead = false;
      teleport(S, false); quiet(); clean(); vec3 fw = V(sinf(0.4f), 0, -cosf(0.4f)), hp_ = S + fw * 7; hp_.y = g.groundAt(hp_.x, hp_.z, CH - 3); g.spawnMobAt(M_HEAP, hp_); vec3 tk = hp_ + fw * 1.5f; g.spawnMobAt(M_TICK, tk); sim(0.9f, 9); float fed = g.mobs.empty() ? 0 : g.mobs[0].fed, hh = g.mobs.empty() ? 0 : g.mobs[0].hp; int n0 = (int)g.mobs.size();
      if (!g.mobs.empty()) { vec3 h = g.mobs[0].p; g.fly = true; g.pos = h - fw * 4.2f + V(0, 0.3f, 0); g.unstick(); lookAt(h + V(0, 1.35f, 0)); clean(); g.parts.clear(); renderNow("36_heap.png"); g.fly = false; g.hitMob(g.mobs[0], 999, g.pos); sim(0.2f, 2); } int dr = 0; for (auto& o : g.mobs) if (o.alive && o.type == M_DRAGGER) dr++; LOG("heap test: %s (ate %.0f, %.0f hp, %d let go, %d)", fed >= 1 && hh > 220 && dr == 3 && g.stKills[M_HEAP] == 1 ? "ok" : "FAILED", fed, hh, dr, n0);
      teleport(S, false); quiet(); clean(); g.yaw = 0.6f; g.pitch = 0; g.blinkP = 0.075f; renderNow("37b_lids.png"); g.blinkP = 0; sim(0.7f, 14); quiet(); clean(); renderNow("37_blink.png"); sim(1.0f, 10); LOG("blink test: %s", g.blinkP < 0 ? "ok" : "FAILED"); return; }
    // 8: a working farm: gnawer pit, hauler, brooder, digester around a bladder
    if (part == 4 || part == 5) { teleport(S, false); quiet(); sim(0.5f, 15);
      int bx = sx - 1, bz = sz - 4; int by = (int)g.groundAt(bx + 0.5f, bz + 0.5f, CH - 3); w.set(bx, by, bz, BLADDER); Bladder nb = {}; nb.x = bx; nb.y = by; nb.z = bz; nb.c[FLESH] = 14; nb.c[SKIN] = 6; g.bladders.push_back(nb);
      g.spawnCreature(C_GNAWER, sx, sz - 10, MUSCLE); g.spawnCreature(C_GNAWER, sx + 4, sz - 12, MUSCLE); g.spawnCreature(C_HAULER, sx - 3, sz - 6, BONE);
      g.spawnCreature(C_BROODER, sx + 4, sz - 4, FAT); g.spawnCreature(C_DIGESTER, sx + 1, sz - 3, STOMACH);
      g.spawnCreature(C_GUARDIAN, sx - 4, sz - 9, TEETH); g.spawnCreature(C_GLOWWORM, sx + 2, sz + 1, PUS); g.cr.back().level = 2; g.cr[0].level = 1;
      int give[][2] = { {HEART, 3}, {MUSCLE, 7}, {BONE, 12}, {FLESH, 31}, {FAT, 9}, {SKIN, 14}, {BLADDER, 2}, {BONEBRICK, 16}, {MARROW, 4}, {BLOOD, 11}, {TEETH, 6}, {EYE, 2}, {I_ICHOR, 5}, {HAIR, 6}, {GRISTLE, 4}, {NERVE, 3}, {LIVER, 2}, {PUS, 3}, {I_CLUB, 1} };
      for (auto& k : give) g.inv[k[0]] = k[1]; g.selType = HEART; g.objIdx = 6; g.food = 64; g.hp = 82;
      g.spawnT = 1e9f; sim(30.0f, 20);
      for (int i = 0; i < 2; i++) { vec3 tp = V(sx - 2.0f + i * 3, 0, sz - 13.0f); tp.y = g.groundAt(tp.x, tp.z, CH - 3); g.spawnMobAt(M_MEATLING, tp); }
      teleport(S + V(1.5f, 3.2f, 5.0f), true); lookAt(V(sx + 1.0f, S.y - 1.0f, sz - 7.0f)); g.toasts.clear(); sim(0.4f, 4); g.toasts.clear();
      if (part == 5) { LARGE_INTEGER f, a, b; QueryPerformanceFrequency(&f); for (int i = 0; i < 30; i++) renderNow(0); vkDeviceWaitIdle(g_r.dev); QueryPerformanceCounter(&a); LONGLONG up = 0, bl = 0; for (int i = 0; i < 300; i++) { pump(); LARGE_INTEGER t0, t1, t2; QueryPerformanceCounter(&t0); g.update(1.0f / 60); QueryPerformanceCounter(&t1); Cam cc = g.camera(1280, 720); g.draw(cc); QueryPerformanceCounter(&t2); up += t1.QuadPart - t0.QuadPart; bl += t2.QuadPart - t1.QuadPart; renderNow(0); } vkDeviceWaitIdle(g_r.dev); QueryPerformanceCounter(&b); a.QuadPart += bl;   // the extra draw() is only there to time it
          size_t sv = 0; for (auto& s : g.splats) sv += s.v.size(); LOG("  of that: %.2f ms update, %.2f ms building what moves; %d particles, %d splats (%d vertices), %d chunks (%d vertices)", up * 1000.0 / f.QuadPart / 300, bl * 1000.0 / f.QuadPart / 300, (int)g.parts.size(), (int)g.splats.size(), (int)sv, (int)g.drawList.size(), (int)g_r.staticVerts);
          LOG("speed: %.2f ms a frame at 1280x720, %d dynamic vertices", (b.QuadPart - a.QuadPart) * 1000.0 / f.QuadPart / 300, (int)(g.dyn.size() + g.dynLiq.size()));
          // the same view without arms, Strung and faces' bodies, then almost nothing but sky: if the sky is slow too, the graphics card is busy with something else
          auto timed = [&](int n) { vkDeviceWaitIdle(g_r.dev); QueryPerformanceCounter(&a); for (int i = 0; i < n; i++) { pump(); renderNow(0); } vkDeviceWaitIdle(g_r.dev); QueryPerformanceCounter(&b); return (b.QuadPart - a.QuadPart) * 1000.0 / f.QuadPart / n; };
          double still = timed(100); g.noProps = true; double bare = timed(100); g.noProps = false; g.pos.y += 200; g.pitch = 1.5f; double sky = timed(100); LOG("  standing still %.2f ms, without arms and Strung %.2f ms, only sky %.2f ms", still, bare, sky); return; }
      renderNow("8_farm.png");
      // 9: closer on the creatures
      Creature* gn = 0; for (auto& c : g.cr) if (c.type == C_GUARDIAN) gn = &c;
      if (gn) { vec3 t = gn->p; teleport(t + V(2.2f, 0.6f, 2.4f), true); lookAt(t + V(0, 0.9f, 0)); sim(0.2f, 3); g.toasts.clear(); renderNow("9_creatures.png"); }
      // 10: fleshcraft
      g.craftOpen = true; sim(0.1f, 3); renderNow("10_craft.png"); g.craftOpen = false; g.helpOpen = true; sim(0.1f, 3); renderNow("16_help.png"); g.helpOpen = false; }
    if (part != 4) return;
    char t[MAX_PATH]; snprintf(t, sizeof t, "%sshots\\test.sav", g_dir); LOG("save test: %s", g.testSaves(t) ? "ok" : "FAILED");
}

int WINAPI WinMain(HINSTANCE hi, HINSTANCE, LPSTR cmd, int) {
    char exe[MAX_PATH]; GetModuleFileNameA(0, exe, MAX_PATH); char* s = strrchr(exe, '\\'); if (s) s[1] = 0; const char* sa = cmd ? strstr(cmd, "--shots") : 0; bool shots = sa != 0; int part = sa ? atoi(sa + 7) : 0;
    char lp[MAX_PATH]; if (part) snprintf(lp, sizeof lp, "%sshots\\part%d.log", exe, part); else snprintf(lp, sizeof lp, "%sjohnjohn.log", exe); g_log = fopen(lp, "w");
    if (shots && !part) { char me[MAX_PATH]; GetModuleFileNameA(0, me, MAX_PATH); SetCurrentDirectoryA(exe); return shotsParent(me); }
    SetProcessDPIAware(); timeBeginPeriod(1);
    bool fresh = cmd && strstr(cmd, "-new"); strcpy(g_dir, exe); g_r.headless = shots;
    if (shots) { g_quiet = true; CreateThread(0, 0, [](LPVOID) -> DWORD { Sleep(100000); LOG("shots: watchdog timeout"); ExitProcess(2); return 0; }, 0, 0, 0); }
    WNDCLASSEXA wc = { sizeof wc }; wc.lpfnWndProc = wndProc; wc.hInstance = hi; wc.hCursor = LoadCursor(0, IDC_ARROW); wc.hIcon = LoadIcon(0, IDI_APPLICATION); wc.lpszClassName = "johnjohn"; RegisterClassExA(&wc);
    int sw = GetSystemMetrics(SM_CXSCREEN), sh = GetSystemMetrics(SM_CYSCREEN); int ww = sw * 3 / 4, wh = sh * 3 / 4; if (shots) { ww = 1280; wh = 720; } RECT r = { 0, 0, ww, wh }; AdjustWindowRect(&r, WS_OVERLAPPEDWINDOW, FALSE);
    g_wnd = CreateWindowExA(0, "johnjohn", "JOHNJOHN: MEATWORLD", WS_OVERLAPPEDWINDOW, (sw - ww) / 2, (sh - wh) / 2, r.right - r.left, r.bottom - r.top, 0, 0, hi, 0); if (!g_wnd) fatal("Could not create a window");
    if (!shots) { RAWINPUTDEVICE rd = { 1, 2, 0, g_wnd }; RegisterRawInputDevices(&rd, 1, sizeof rd); ShowWindow(g_wnd, SW_SHOW); UpdateWindow(g_wnd); }
    g_r.init(g_wnd, hi); g_a.init();
    { // a loading frame while the first chunks grow
        std::vector<UiV> ui; std::vector<VV> none; std::vector<Chunk*> nc; Cam c = {}; c.pos = V(0, 50, 0); c.r = V(1, 0, 0); c.u = V(0, 1, 0); c.f = V(0, 0, -1); c.tx = 1; c.ty = 0.6f; c.zn = 0.05f; c.zf = 400;
        Env e = {}; g_r.frame(c, e, nc, none, none, ui);
    }
    g_game = new Game(); g_game->init(&g_r, &g_a, &g_in, fresh, shots ? 20261212u : 0u);
    if (shots) { g_a.shutdown(); runShots(part); vkDeviceWaitIdle(g_r.dev); LOG("shots: done"); ExitProcess(0); }
    LARGE_INTEGER f, t0, t1; QueryPerformanceFrequency(&f); QueryPerformanceCounter(&t0);
    while (!g_quit) {
        MSG msg; while (PeekMessageA(&msg, 0, 0, 0, PM_REMOVE)) { TranslateMessage(&msg); DispatchMessageA(&msg); }
        if (g_quit) break;
        QueryPerformanceCounter(&t1); float dt = (float)((t1.QuadPart - t0.QuadPart) / (double)f.QuadPart); t0 = t1; dt = clampf(dt, 0.0001f, 0.05f);
        if (g_game->craftOpen && g_in.captured) capture(false);
        static bool wasOpen = false; if (wasOpen && !g_game->craftOpen && g_focus) capture(true);
        keepPointer(g_wnd, g_in.captured); g_game->update(dt); wasOpen = g_game->craftOpen;
        RECT cr; GetClientRect(g_wnd, &cr); float W = (float)tmax(1L, cr.right), H = (float)tmax(1L, cr.bottom);
        Cam c = g_game->camera(W, H);
        g_game->draw(c); g_game->hud(W, H);
        if (g_in.pressed[VK_F12]) { char d[MAX_PATH]; snprintf(d, sizeof d, "%sshots", g_dir); CreateDirectoryA(d, 0); snprintf(g_r.shotPath, sizeof g_r.shotPath, "%sshots\\shot_%u.png", g_dir, (unsigned)GetTickCount()); g_game->toast(0xffc0ffc0, "Screenshot saved to shots\\"); }
        g_in.endFrame();
        if (IsIconic(g_wnd)) { Sleep(20); continue; }
        g_r.frame(c, g_game->env(), g_game->drawList, g_game->dyn, g_game->dynLiq, g_game->ui);
    }
    g_game->save(); capture(false); vkDeviceWaitIdle(g_r.dev); g_a.shutdown(); timeEndPeriod(1);
    return 0;
}
