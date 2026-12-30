// ggcanvas - paint that behaves like paint. Window, pen and mouse, files, main loop.
#include <winsock2.h>
#include <ws2tcpip.h>
#include "study.h"
#include "rainforest.h"
#include "aitool.h"
#include "sculpt/sculpt.h"
#include <shellapi.h>

static App* A; static UI* U; static bool g_run = true, g_pan = false, g_space = false, g_wasPainting = false; static v2 g_panFrom; static double g_last = 0; static float g_pen = -1; static HWND g_w;

static void folder(char* out, const char* sub) { GetModuleFileNameA(0, out, MAX_PATH); char* p = strrchr(out, '\\'); if (p) p[1] = 0; strcat(out, sub); }
// A path an AI gave already (drive.h), or else a file window
static bool askFile(OPENFILENAMEA& o, bool save, const char* tool) { const int k = drive::given(o.lpstrFile, o.nMaxFile, tool); return k ? k > 0 : (save ? GetSaveFileNameA(&o) : GetOpenFileNameA(&o)) != 0; }
// Something that takes minutes. AI programs can still look at it and stop it meanwhile
struct Long { int was; Long() : was(drive::busy.exchange(2)) { drive::halt = false; } ~Long() { drive::busy = was; } };
static bool lose() { const int k = drive::letGo(A->modified, "painting"); return k >= 0 ? k == 1 : MessageBoxA(g_w, "This painting has changes that are not saved. Leave it?", "ggcanvas", MB_OKCANCEL | MB_ICONQUESTION) == IDOK; }
// Very large pictures take a while to write, so that is said first
static void bigNote(const char* what, int per = 1) { if ((double)A->picW() * A->picH() * per * per < 6e7) return; for (int i = 0; i < 3; i++) { U->say(per > 1 || !strcmp(what, "Capturing") ? "%s %d x %d pixels. The title bar shows how far it is, Esc stops it." : "%s %d x %d pixels, this can take a minute or two...", what, A->picW() * per, A->picH() * per); U->build(); A->frame(.001f, U->v, true); } }
// While a picture is written the window answers, but takes nothing except Esc
static bool g_busy = false, g_stopPic = false; static void pump();
static void saveIt() {
    char dir[MAX_PATH + 64], nm[MAX_PATH] = ""; folder(dir, "paintings"); CreateDirectoryA(dir, 0); SYSTEMTIME t; GetLocalTime(&t); snprintf(nm, MAX_PATH, "painting_%04d%02d%02d_%02d%02d%02d", t.wYear, t.wMonth, t.wDay, t.wHour, t.wMinute, t.wSecond);
    OPENFILENAMEA o = { sizeof o }; o.hwndOwner = g_w; o.lpstrFilter = "ggcanvas painting\0*.ggcanvas\0"; o.lpstrFile = nm; o.nMaxFile = MAX_PATH; o.lpstrInitialDir = dir; o.lpstrDefExt = "ggcanvas"; o.Flags = OFN_OVERWRITEPROMPT | OFN_NOCHANGEDIR | OFN_PATHMUSTEXIST; if (!askFile(o, true, "save_file")) return;
    bigNote("Saving"); bool ok = A->save(nm); std::string p = nm; size_t d = p.find_last_of('.'), sl = p.find_last_of('\\'); if (d != std::string::npos && (sl == std::string::npos || d > sl)) p.resize(d); ok = A->exportPng((p + ".png").c_str()) && ok; U->say(ok ? "Saved the painting and a PNG" : "Could not save there");
}
// Just the picture. The ending of the name decides the format; without one, the type picked in the list does.
static void exportIt() {
    int& type = U->expType; const int per = U->expPer; char dir[MAX_PATH + 64], nm[MAX_PATH + 8] = ""; folder(dir, "paintings"); CreateDirectoryA(dir, 0); SYSTEMTIME t; GetLocalTime(&t); snprintf(nm, MAX_PATH, "picture_%04d%02d%02d_%02d%02d%02d", t.wYear, t.wMonth, t.wDay, t.wHour, t.wMinute, t.wSecond);
    OPENFILENAMEA o = { sizeof o }; o.hwndOwner = g_w; o.lpstrFilter = "PNG, exact (*.png)\0*.png\0JPG, smaller file (*.jpg)\0*.jpg;*.jpeg\0"; o.nFilterIndex = type; o.lpstrFile = nm; o.nMaxFile = MAX_PATH; o.lpstrInitialDir = dir; o.lpstrTitle = "Capture"; o.Flags = OFN_OVERWRITEPROMPT | OFN_NOCHANGEDIR | OFN_PATHMUSTEXIST; if (!askFile(o, true, "export_picture")) return;
    type = o.nFilterIndex == 2 ? 2 : 1; if (!isJpg(nm) && !hasExt(nm, ".png")) { strcat(nm, type == 2 ? ".jpg" : ".png"); if (GetFileAttributesA(nm) != INVALID_FILE_ATTRIBUTES && MessageBoxA(g_w, "There is a picture with that name already. Replace it?", "ggcanvas", MB_OKCANCEL | MB_ICONQUESTION) != IDOK) return; }
    bigNote("Capturing", per); g_busy = true; g_stopPic = false; drive::halt = false; A->told = [](float f) { char b[64]; snprintf(b, 64, "ggcanvas - capturing, %.0f%%", f * 100); SetWindowTextA(g_w, b); pump(); return !g_stopPic; };
    const bool ok = A->capture(nm, per); A->told = nullptr; g_busy = false; SetWindowTextA(g_w, "ggcanvas"); if (ok) U->say("Captured a %s, %d x %d pixels", isJpg(nm) ? "JPG" : "PNG", A->picW() * per, A->picH() * per); else U->say(g_stopPic ? "Stopped. Nothing was saved" : "Could not save there. Is the disk full?");
}
// The strokes once more, as an MP4
static Rescue* R_ = 0; static std::string g_filmTo; // g_filmTo: an AI asked for a video with that name, and the main loop makes it
static void filmIt() {
    char dir[MAX_PATH + 64], nm[MAX_PATH + 8] = ""; folder(dir, "paintings"); CreateDirectoryA(dir, 0); SYSTEMTIME t; GetLocalTime(&t); snprintf(nm, MAX_PATH, "making_%04d%02d%02d_%02d%02d%02d", t.wYear, t.wMonth, t.wDay, t.wHour, t.wMinute, t.wSecond);
    OPENFILENAMEA o = { sizeof o }; o.hwndOwner = g_w; o.lpstrFilter = "MP4 video (*.mp4)\0*.mp4\0"; o.lpstrFile = nm; o.nMaxFile = MAX_PATH; o.lpstrInitialDir = dir; o.lpstrTitle = "Video of the painting being made"; o.lpstrDefExt = "mp4"; o.Flags = OFN_OVERWRITEPROMPT | OFN_NOCHANGEDIR | OFN_PATHMUSTEXIST; if (!g_filmTo.empty()) { snprintf(nm, MAX_PATH, "%s", g_filmTo.c_str()); g_filmTo.clear(); } else if (!GetSaveFileNameA(&o)) return; Long long_;
    // the painting waits in memory meanwhile, so what is not saved gets a copy on the disk first
    for (int i = 0; i < 2; i++) { U->say("Painting it once more. The title bar shows how far it is, Esc stops it"); U->build(); A->frame(.001f, U->v, true); } if (A->modified && R_) R_->keep();
    g_busy = true; g_stopPic = false; Film f(*A, *U); f.show = true; f.tell = [](float k) { char b[64]; snprintf(b, 64, "ggcanvas - making the video, %.0f%%", k * 100); SetWindowTextA(g_w, b); pump(); if (!g_run) g_stopPic = true; return !g_stopPic; }; Film::Opt q; q.tall = U->filmTall; q.secs = UI::filmSecs(U->filmLong); q.brush = U->filmBrush; q.bench = U->filmBench;
    const Film::Res r = f.make(nm, q); g_busy = false; SetWindowTextA(g_w, "ggcanvas"); const int n = (int)(f.frames / (float)Mp4Out::FPS + .5f);
    if (r == Film::DONE) U->say("Made a video of %d:%02d, %d x %d pixels", n / 60, n % 60, f.W, f.H); else U->say(r == Film::STOPPED ? "Stopped. No video was saved" : r == Film::MEMORY ? "Not enough free memory to paint it a second time" : r == Film::ENCODER ? "This Windows has no H.264 encoder. The Media Feature Pack adds it" : r == Film::NOTHING ? "The strokes of this painting were not recorded" : "Could not write the video. Is the disk full?");
}
static void openIt() {
    if (!lose()) return; char dir[MAX_PATH + 64], nm[MAX_PATH] = ""; folder(dir, "paintings"); OPENFILENAMEA o = { sizeof o }; o.hwndOwner = g_w; o.lpstrFilter = "ggcanvas painting\0*.ggcanvas\0"; o.lpstrFile = nm; o.nMaxFile = MAX_PATH; o.lpstrInitialDir = dir; o.Flags = OFN_FILEMUSTEXIST | OFN_NOCHANGEDIR; if (!askFile(o, false, "open_file")) return;
    if (A->open(nm)) { U->fit(); U->say("Opened"); } else U->say("That file is not a painting this version can open");
}
// A picture to paint from, shown beside the canvas
static void useRef(const char* path) { Reference r; if (!r.load(path)) { U->say("Could not read that picture. PNG, JPG, BMP, GIF and TIFF work"); return; } if (!A->vk.setPicture(r.px.data(), r.w, r.h)) { U->say("Not enough graphics memory for that picture"); return; } U->ref = std::move(r); U->refOn = true; U->say("Click a color in the picture to find its tubes"); }
static void refIt() { char nm[MAX_PATH] = ""; OPENFILENAMEA o = { sizeof o }; o.hwndOwner = g_w; o.lpstrFilter = "Pictures\0*.png;*.jpg;*.jpeg;*.bmp;*.gif;*.tif;*.tiff\0"; o.lpstrFile = nm; o.nMaxFile = MAX_PATH; o.lpstrTitle = "Reference picture"; o.Flags = OFN_FILEMUSTEXIST | OFN_NOCHANGEDIR; if (askFile(o, false, "reference_picture")) useRef(nm); }
// Files dropped on the window: a painting is opened, anything else is taken for a reference picture
static bool goSculpt(); static std::string g_dropped; static void takeDropped() { const std::string p = std::move(g_dropped); g_dropped.clear(); if (hasExt(p.c_str(), ".ggsculpt")) { if (goSculpt()) sculpt::openFile(p.c_str()); return; } if (!hasExt(p.c_str(), ".ggcanvas")) { useRef(p.c_str()); return; } if (!lose()) return; if (A->open(p.c_str())) { U->fit(); U->say("Opened"); } else U->say("That file is not a painting this version can open"); }
// After the program ended without a proper goodbye
static void comeBack() {
    const std::string q = "ggcanvas closed before this painting was saved. The copy is from " + R_->when() + ".\n\nBring it back? If not, it stays in the paintings folder."; if (MessageBoxA(g_w, q.c_str(), "ggcanvas", MB_YESNO | MB_ICONQUESTION) == IDYES) { if (R_->bring()) { U->fit(); U->say("Here it is again. It is still not saved"); return; } }
    const std::string n = R_->aside(); U->say(R_->have ? "Could not move the unsaved painting" : "Kept as %s", n.c_str());
}
static void showIt(int i) { if (!lose()) return; if (A->open(UI::showPath(i).c_str())) { U->gallery = false; U->fit(); U->say("%s, %s", UI::show(i).title, UI::show(i).manner); } else U->say("Could not open that one"); }
static void pump() { MSG m; while (PeekMessageA(&m, 0, 0, 0, PM_REMOVE)) { if (m.message == WM_QUIT) g_run = false; TranslateMessage(&m); DispatchMessageA(&m); }
    if (drive::poll) drive::poll(); if (drive::halt || (drive::on && drive::stop)) { if (g_busy) g_stopPic = true; if (U->live) U->stopLive = true; } }
// The program paints one of the gallery pictures by itself, in the window. Its strokes come from masters.h as mouse samples; about
// thirty times a second the window gets its turn in between.
struct Stop {}; static double g_watchFor = 0; static void key(WPARAM k, bool ctrl); // g_watchFor: tests stop watching at that time
static void watch(int i) {
    if (!lose()) return; Long long_; App& a = *A; UI& u = *U; u.gallery = false; if (fabsf(g_B / g_Z / 64 - 1) > .04f) { a.vk.sheetS = 1; a.setGrid(g_Z, a.vk.blockFor(g_Z), false); }
    struct Bench { float size[NTOOL], stiff[NTOOL], thick[NTOOL], turn[NTOOL], parts[NPIG], thin, med, load, body, press, tilt; int bristles[NTOOL], opt[NTOOL], type, tool, mixHow; double speed; bool redip, follow, ruler; } b; auto keep = [&](auto f) { f(b.size, a.size); f(b.stiff, a.stiff); f(b.thick, a.thick); f(b.turn, a.turn); f(b.parts, a.parts); f(b.thin, a.thin); f(b.med, a.med); f(b.load, a.load); f(b.body, a.body); f(b.press, a.press); f(b.tilt, a.tilt); f(b.bristles, a.bristles); f(b.opt, a.opt); f(b.type, a.type); f(b.tool, a.tool); f(b.mixHow, a.mixHow); f(b.speed, a.timeScale); f(b.redip, a.redip); f(b.follow, a.follow); f(b.ruler, a.ruler); };
    keep([](auto& to, auto& from) { memcpy(&to, &from, sizeof to); }); for (int t = 0; t < NTOOL; t++) { a.stiff[t] = TOOL[t].stiff; a.thick[t] = a.turn[t] = 0; a.bristles[t] = 0; } for (int t = 0; t <= T_COMB; t++) a.opt[t] = 0; a.opt[T_HAIR] = 0; a.mixHow = 0; a.follow = true; a.ruler = false; a.timeScale = 1;
    UI ghost(a); Test t(a, ghost); Masters m(t); u.live = true; u.stopLive = false; u.liveNo = i; u.liveAt = { -999, 0 }; u.liveStep = "Thinking about the picture"; u.build(); a.vk.setScreen(u.W, u.H); a.frame(.001f, u.v, true); m.tell = [&](const char* s) { u.liveStep = s; }; double last = 0;
    a.pulse = [&]() { const double n = nowSec(); if (n - last < .033) return; pump(); if (g_watchFor > 0 && n > g_watchFor) { g_watchFor = 0; u.build(); a.frame(.0005f, u.v, false); a.vk.grab("test_results/gallery_live.png", a.vk.scr); key(VK_ESCAPE, false); } if (!g_run || u.stopLive) throw Stop(); if (!IsIconic(g_w)) { u.liveStrokes = m.h.strokes; u.build(); a.vk.setScreen(u.W, u.H); a.frame(.0005f, u.v, true); } last = nowSec(); };
    bool whole = true; try { m.live(i + 1); } catch (Stop&) { whole = false; }
    a.pulse = nullptr; a.skip = 0; a.st.on = false; while (!a.ops.empty()) a.frame(1 / 60.0f, {}, false); keep([](auto& from, auto& to) { memcpy(&to, &from, sizeof to); }); a.angle = a.contentAng = a.turn[a.tool]; a.hand = 0; a.reload(true); u.live = u.down = false; u.act = 0; u.fit(); u.say(whole ? "Done and dry. %d strokes" : "It is yours now. %d strokes so far", m.h.strokes);
}
// The gallery page, opening a picture from it, and half a minute of live painting that is broken off with Esc
static void press(v2 p, bool pen); static void moved(v2 p); static void released();
static void testGallery(Test& t) {
    App& a = *A; UI& u = *U; u.W = 1600; u.H = 900; a.vk.setScreen(1600, 900); a.modified = false; u.askGallery(); t.screen("gallery_page"); int n = 0; for (int i = 0; i < 6; i++) n += u.there[i]; LOG("       %d of 6 files are there", n);
    for (int i = 0; i < 6; i++) if (u.there[i]) { u.gallery = true; showIt(i); t.ok(!u.gallery && !a.modified, "opened %s", UI::show(i).title); }
    a.size[T_FLAT] = 17; a.setTool(T_FLAT); a.modified = false; const double t0 = nowSec(); g_watchFor = t0 + 30; watch(3); const double took = nowSec() - t0; t.ok(took < 40 && !u.live && !a.pulse, "watched it paint for %.0f s, and Esc stopped it", took); t.ok(u.liveStrokes > 40, "%d strokes by then", u.liveStrokes); t.ok(a.size[T_FLAT] == 17 && a.tool == T_FLAT && a.bristles[T_FLAT] == 0, "my own brush is as I left it"); t.ok(a.modified, "what it painted counts as not saved"); u.fit(); t.screen("gallery_after");
    // files dropped on the window, and the eyedropper, through the same calls as the real mouse
    a.modified = false; g_dropped = UI::showPath(5); takeDropped(); t.ok(g_dropped.empty() && !a.modified && a.studio > 0, "a painting dropped on the window opens"); a.exportPng("test_results/t_drop.jpg"); g_dropped = "test_results/t_drop.jpg"; takeDropped(); t.ok(u.refOn && u.ref.w == tmin((int)Reference::MOST, a.picW()) && u.ref.name == "t_drop.jpg", "a picture dropped on it becomes the reference"); DeleteFileA("test_results/t_drop.jpg"); u.fit(); u.build(); const v2 c = { u.W * .55f, u.H * .4f }; u.drop = true; press(c, false); const bool none = !a.st.on && u.wantSample; released(); u.build(); t.ok(none && u.mixOn && !u.drop && !a.modified, "the eyedropper takes a color and does not paint"); press(c, false); const bool on = a.st.on; released(); t.ok(on, "the next press paints again"); const Rect b = u.refBox(); press({ b.x + b.w / 2, b.y + b.h / 2 }, false); t.ok(!a.st.on, "a press on the picture does not paint under it"); released(); t.settle(); key('T', false); t.ok(u.refCast, "T lays it over the canvas"); key('T', false); t.ok(!u.refCast && u.refOn, "and takes it off"); u.refOn = u.mixOn = false; a.modified = false;
}
// Painting and sculpting. The sculpting mode covers the canvas (sculpt/sculpt.h), and the studio clock stands still meanwhile.
static bool g_sculpt = false; static HINSTANCE g_hi;
static bool goSculpt() {
    U->wantSculpt = false; if (g_sculpt) return true; if (U->live || U->cap || g_busy) return false; if (A->st.on) released(); U->help = U->fresh = U->gallery = false; if (!sculpt::started()) for (int i = 0; i < 2; i++) { U->say("Getting the clay out..."); U->build(); A->frame(.001f, U->v, true); }
    vkDeviceWaitIdle(A->vk.dev); std::string why; if (!sculpt::open(g_w, g_hi, U->user, g_quiet, [] { if (R_ && A->modified) R_->keep(); }, why)) { U->say("Could not start sculpting: %s", why.c_str()); SetFocus(g_w); return false; } sculpt::takeHands(); drive::mode = 1; g_sculpt = true; return true;
}
static void goPaint() { if (!g_sculpt) return; g_sculpt = g_space = g_pan = false; drive::mode = 0; U->user = sculpt::uiSize(); sculpt::hide(); U->down = false; A->vk.dirty = true; SetFocus(g_w); }
// One turn of the main loop while sculpting
static void sculptTurn() { if (!sculpt::frame()) g_run = false; const std::string f = sculpt::takePainting(); const bool back = sculpt::wantsPaint(); if (g_run && (back || !f.empty())) { goPaint(); g_dropped = f; } }
// Over to the sculpting mode and back with a painting on the easel, by the same messages as the real mouse and keyboard
static void testModes(Test& t) {
    App& a = *A; UI& u = *U; u.W = 1600; u.H = 900; a.vk.setScreen(1600, 900); a.modified = false; t.paint(0, { 3, 10 }, T_FLAT, 17); const v2 m0 = { 560, 300 }; u.fit(); u.build(); press(m0, false); for (int i = 1; i <= 20; i++) { moved(m0 + v2{ i * 22.0f, i * 9.0f }); u.build(); a.frame(1 / 60.0f, u.v, false); } released(); t.settle(); t.ok(a.modified, "a stroke on the canvas"); t.screen("modes_paint");    u.m = { 186, 22 }; press(u.m, false); u.build(); released(); t.ok(u.wantSculpt, "the Sculpt button asks for it"); const double t0 = nowSec(); goSculpt(); t.ok(g_sculpt && sculpt::started(),"the sculpting mode opens, in %.1f s", nowSec() - t0); if (!g_sculpt) return; HWND w = sculpt::window(); auto turns = [](int n) { for (int i = 0; i < n && g_sculpt; i++) sculptTurn(); }; turns(12);
    RECT c; GetClientRect(w, &c); const RECT was = c; auto send = [&](UINT m, float x, float y) { SendMessageA(w, m, m == WM_LBUTTONUP ? 0 : MK_LBUTTON, MAKELPARAM((int)x, (int)y)); }; t.ok(c.right > 1000 && !sculpt::changed(), "it covers the window, %d x %d", (int)c.right, (int)c.bottom); const float cx = c.right * .49f, cy = c.bottom * .5f; const double v0 = sculpt::volume();
    send(WM_LBUTTONDOWN, cx - 90, cy); for (int i = 0; i < 24; i++) { send(WM_MOUSEMOVE, cx - 90 + i * 8, cy + (i % 5)); turns(1); } send(WM_LBUTTONUP, cx + 90, cy); turns(30); t.ok(sculpt::changed(), "a thumb over the clay with the mouse"); const double v1 = sculpt::volume(); t.ok(fabs(v1 - v0) < v0 * .003, "which moves it and takes nothing: %.1f and %.1f cm3", v0, v1); turns(60); t.ok(sculpt::picture("test_results/modes_sculpt.png"), "picture");
    SendMessageA(w, WM_KEYDOWN, VK_F2, 0); turns(2); t.ok(!g_sculpt && !(GetWindowLongA(w, GWL_STYLE) & WS_VISIBLE),"F2 goes back to the canvas"); auto bytes = [](const char* p) { std::vector<u8> b; if (FILE* f = fopen(p, "rb")) { u8 q[4096]; size_t n; while ((n = fread(q, 1, 4096, f)) > 0) b.insert(b.end(), q, q + n); fclose(f); } return b; }; auto picture = [&]() { const char* f = "test_results/modes_now.png"; a.exportPng(f); std::vector<u8> b = bytes(f); DeleteFileA(f); return b; };
    press(m0 + v2{ 0, 160 }, false); for (int i = 1; i <= 10; i++) { moved(m0 + v2{ i * 30.0f, 160 }); u.build(); a.frame(1 / 60.0f, u.v, false); } t.ok(a.st.on, "and can be painted on"); released(); t.settle(); key(VK_F2, false); t.ok(u.wantSculpt, "F2 asks for sculpting too"); const std::vector<u8> pic0 = picture(), pic1 = picture(); t.ok(!pic0.empty() && pic0 == pic1, "two pictures of the painting are the same file"); const double t1 = nowSec(); goSculpt(); turns(2); t.ok(g_sculpt && nowSec() - t1 < 2, "the second time it takes %.2f s", nowSec() - t1); t.ok(sculpt::changed() && fabs(sculpt::volume() - v1) < .01, "the piece has waited too");
    SetWindowPos(g_w, 0, 0, 0, 1300, 800, SWP_NOMOVE | SWP_NOZORDER | SWP_NOACTIVATE); turns(20); GetClientRect(w, &c); t.ok(c.right != was.right && c.right > 1000, "it follows the size of the window: %d x %d", (int)c.right, (int)c.bottom); sculpt::picture("test_results/modes_small.png"); const float S = tmin(c.right / 1600.0f, c.bottom / 900.0f) > .7f ? tmin(c.right / 1600.0f, c.bottom / 900.0f) : .7f; send(WM_LBUTTONDOWN, 126 * S, 22 * S); turns(1); if (g_sculpt) send(WM_LBUTTONUP, 126 * S, 22 * S); turns(2); t.ok(!g_sculpt, "the Paint button goes back"); t.ok(picture() == pic1, "and the wet painting is exactly as it was");
    u.build(); a.vk.setScreen(u.W, u.H); a.frame(1 / 60.0f, u.v, true); t.ok(sculpt::complaints() == 0 && a.vk.complaints == 0, "no complaints from Vulkan: %d painting, %d sculpting", a.vk.complaints, sculpt::complaints()); LOG("       %.0f MB free on the card with both open", a.vk.freeCardMB()); a.modified = false;
}
static void rightDown(v2 p) { U->m = p; v2 c; if (U->live || U->gallery) return; if (U->cap) { U->right = true; return; } if (A->ruler && !U->modal() &&!U->overPanel && !A->st.on && U->pick(p, c) == 0) { A->rulA = A->rulB = c; U->ruling = true; } else U->right = true; }
static float pressure() { return g_pen >= 0 ? g_pen : A->press; }
static void press(v2 p, bool pen) {
    U->m = p; U->overPanel = U->over(p); if (U->live || U->cap) { U->down = U->click = true; return; } if (g_space) { g_pan = true; g_panFrom = p; return; } U->down = true; v2 c; int r = U->modal() ? -1 : U->pick(p, c);
    // the eyedropper: once after its button was pressed, or any time with Alt held
    if (r >= 0 && (U->drop || drive::held(VK_MENU))) { if (A->regionAt(c) == r) { U->sampleC = c; U->wantSample = true; U->drop = false; } return; }
    if (r >= 0) { A->hand = pen ? 2 : 1; if (const int up = A->stand(r)) U->say(up > 0 ? "The easel stands up, so the spray paint can run" : "The canvas lies flat again"); g_last = drive::now(nowSec()); U->handDown(c, pressure(), r, g_last); g_wasPainting = true; } else U->click = true;
}
static void moved(v2 p) {
    if (g_pan) { U->pan = U->pan + p - g_panFrom; g_panFrom = p; } U->m = p; if (A->st.on && !U->live) { double n = drive::now(nowSec()); if (U->handMove(U->toCellLocked(p, A->st.region), pressure(), n, (float)clampv(n - g_last, .001, .1))) g_last = n; }
}
static void released() { U->ruling = false; if (A->st.on && !U->live) U->handUp(pressure(), (float)clampv(drive::now(nowSec()) - g_last, 0.0, 5.0)); U->down = false; g_pan = false; }
// one notch of the wheel or one key press turns the tool by 7.5 degrees
static const float TURN = 7.5f * 3.14159265f / 180;
static void turned(float d) { if (U->wheelCap(d) || U->modal() || U->live || U->wheelRoom(d)) return; if (drive::held(VK_MENU)) A->turnBy(d * TURN); else if (drive::held(VK_SHIFT)) A->size[A->tool] = clampv(A->size[A->tool] * powf(1.1f, d), App::mmMin(A->tool), App::mmMax(A->tool)); else if (drive::held(VK_CONTROL)) A->press = clampv(A->press + d * .05f, .03f, 1.0f); else if (!U->overPanel) U->zoomAt(U->m, powf(1.15f, d)); }
static void key(WPARAM k, bool ctrl) {
    if (k == VK_F3) { drive::wantWindow = true; return; } if (U->live) { if (k == VK_ESCAPE) U->stopLive = true; return; } if (k == VK_ESCAPE) { if (U->cap) U->shut = true; U->drop = false; U->help = U->fresh = U->gallery = false; return; } if (U->cap) { if (ctrl && (k == 'S' || k == 'E')) U->wantExport = true; return; } if (k == VK_F1) { U->gallery = false; U->help = !U->help; return; } if (k == VK_F2 && !A->st.on) { U->wantSculpt = true; return; } if (U->modal()) return; float& sz = A->size[A->tool];
    if (ctrl) { if (k == 'Z') U->say("No undo, like real life. Wipe it, scrape it or paint over it."); if (k == 'S') U->wantSave = true; if (k == 'E') U->askCapture(); if (k == 'O') U->wantOpen = true; if (k == 'N') U->askNew(); if (k == VK_OEM_PLUS || k == VK_ADD) U->user = tmin(2.0f, U->user + .1f); if (k == VK_OEM_MINUS || k == VK_SUBTRACT) U->user = tmax(.7f, U->user - .1f); return; }
    if (k >= '1' && k <= '6') A->setType((int)(k - '1')); if (k == 'R') A->reload(false); if (k == 'F') U->fit(); if (k == 'L') U->askScene(); if (k == 'W') A->dampView = !A->dampView; if (k == 'B') U->showBrush = !U->showBrush; if (k == 'T') { if (!U->ref.w) U->wantRef = true; else { U->refCast = !(U->refOn && U->refCast); U->refOn = true; } } if (k == VK_OEM_4) sz = tmax(App::mmMin(A->tool), sz / 1.12f); if (k == VK_OEM_6) sz = tmin(App::mmMax(A->tool), sz * 1.12f); if (k == VK_OEM_COMMA) A->turnBy(-TURN); if (k == VK_OEM_PERIOD) A->turnBy(TURN); if (k == VK_SPACE) g_space = true;
}
static LRESULT CALLBACK proc(HWND w, UINT m, WPARAM a, LPARAM l) {
    if (!A || !U) return DefWindowProcA(w, m, a, l); v2 p = { (float)GET_X_LPARAM(l), (float)GET_Y_LPARAM(l) };
    if (g_busy) { if ((m == WM_KEYDOWN && a == VK_ESCAPE) || m == WM_CLOSE) g_stopPic = true; if (m == WM_CLOSE || (m >= WM_KEYFIRST && m <= WM_KEYLAST) || (m >= WM_MOUSEFIRST && m <= WM_MOUSELAST) || m == WM_POINTERDOWN || m == WM_POINTERUPDATE || m == WM_POINTERUP) return 0; }
    // the window closes once the tool of the AI has let go of everything
    if (drive::on && m == WM_CLOSE) { drive::stop = drive::leave = true; return 0; } if (drive::takes(m, a)) return 0;
    switch (m) {
    case WM_POINTERDOWN: case WM_POINTERUPDATE: case WM_POINTERUP: {
        POINTER_PEN_INFO pi; if (!GetPointerPenInfo(GET_POINTERID_WPARAM(a), &pi)) break; POINT q = pi.pointerInfo.ptPixelLocation; ScreenToClient(w, &q); p = { (float)q.x, (float)q.y }; g_pen = (pi.penMask & PEN_MASK_PRESSURE) ? tmax(.02f, pi.pressure / 1024.0f) : A->press;
        // tilt comes in degrees from upright, twist in degrees round the pen's own axis; many pens report neither
        auto lean = [](int d) { return clampv(d / 60.0f, -1.0f, 1.0f); }; A->penTilt = { pi.penMask & PEN_MASK_TILT_X ? lean(pi.tiltX) : 0.0f, pi.penMask & PEN_MASK_TILT_Y ? lean(pi.tiltY) : 0.0f }; if (len(A->penTilt) < .25f) A->penTilt = {}; if (len(A->penTilt) > 1) A->penTilt = A->penTilt * (1 / len(A->penTilt)); A->penTwist = pi.penMask & PEN_MASK_ROTATION ? pi.rotation * 3.14159265f / 180 : -1.0f;
        if (m == WM_POINTERDOWN) { if (pi.penFlags & PEN_FLAG_BARREL) rightDown(p); else press(p, true); } else if (m == WM_POINTERUP) { released(); g_pen = -1; } else moved(p); return 0; }
    case WM_LBUTTONDOWN: SetCapture(w); g_pen = -1; press(p, false); return 0; case WM_LBUTTONUP: released(); ReleaseCapture(); return 0; case WM_MOUSEMOVE: moved(p); return 0;
    case WM_RBUTTONDOWN: rightDown(p); if (U->ruling) SetCapture(w); return 0; case WM_RBUTTONUP: if (U->ruling) { U->ruling = false; ReleaseCapture(); } return 0; case WM_MBUTTONDOWN: if (U->cap) return 0; SetCapture(w); g_pan = true; g_panFrom = p; return 0; case WM_MBUTTONUP: g_pan = false; ReleaseCapture(); return 0; case WM_CAPTURECHANGED: if (A->st.on) released(); U->down = false; g_pan = false; return 0;
    case WM_MOUSEWHEEL: turned(GET_WHEEL_DELTA_WPARAM(a) / 120.0f); return 0;
    // letting go of Alt after turning a tool must not open the window menu and swallow the next key
    case WM_SYSCOMMAND: if ((a & 0xfff0) == SC_KEYMENU && l == 0) return 0; break;
    case WM_KEYDOWN: key(a, GetKeyState(VK_CONTROL) < 0); return 0; case WM_KEYUP: if (a == VK_SPACE) g_space = false; return 0; case WM_KILLFOCUS: g_space = false; if (A->st.on && !U->live) released(); return 0;
    case WM_SIZE: if (a != SIZE_MINIMIZED && LOWORD(l) && HIWORD(l)) { bool f = U->W != LOWORD(l) || U->H != HIWORD(l); U->W = LOWORD(l); U->H = HIWORD(l); A->vk.dirty = true; if (f) U->zoom = 0; if (g_sculpt) sculpt::fit(); } return 0; case WM_SETFOCUS: if (g_sculpt) sculpt::focus(); return 0;
    case WM_GETMINMAXINFO: ((MINMAXINFO*)l)->ptMinTrackSize = { 1180, 690 }; return 0; case WM_SETCURSOR: if (LOWORD(l) == HTCLIENT) { v2 c; SetCursor(LoadCursorA(0, !U->modal() && !U->live && U->pick(U->m, c) >= 0 ? (LPCSTR)IDC_CROSS : (LPCSTR)IDC_ARROW)); return TRUE; } break;
    case WM_DROPFILES: { char f[MAX_PATH] = ""; if (DragQueryFileA((HDROP)a, 0, f, MAX_PATH) && !U->live) g_dropped = f; DragFinish((HDROP)a); return 0; }
    // Windows is shutting down or signing out, and will not wait for an answer
    case WM_ENDSESSION: if (a && R_ && A->modified && !g_busy && !U->live) R_->keep(); return 0;
    case WM_ERASEBKGND: return 1; case WM_CLOSE: if (sculpt::canLeave() && lose()) { g_run = false; sculpt::quit(); } return 0; }
    return DefWindowProcA(w, m, a, l);
}
// ---- one turn of the main loop ----
static double g_turn = 0; // when it began, or when the last thing that took long was over
// A tool that is held still goes on working. The can goes by the clock, on screens of any speed.
static void idle(double n, float dt) {
    App* a = A; if (U->handWait(n)) g_last = n; static double owed = 0; if (!a->st.on || n - g_last <= .05 || idleHeld(a->tool)) return; if (a->tool != T_CAN) a->dwell(); else for (owed = tmin(owed + dt, .06); owed >= 1 / 60.0; owed -= 1 / 60.0) a->dwell(); }
// shown: the interface is built and there is a picture. there: the window can show it
static void paintTurn(double n, float dt, bool shown, bool there) {
    App* a = A; UI* u = U; u->shift = drive::held(VK_SHIFT); idle(n, dt);
    // a new grid takes a moment to make, so the message about it is shown first
    if (u->wantGrid && !--u->wantGrid) { u->changeGrid(); g_turn = nowSec(); } if (!shown) { a->frame(dt, {}, false); return; } u->build(); a->vk.setScreen(u->W, u->H); a->frame(dt, u->v, there); }
// What was asked for with a button or a key. Jobs of several minutes are left for the main loop when an AI asks, as it wants an answer
// before that; what they would throw away is asked for right here.
static void wants() {
    UI* u = U; const bool ai = drive::on; const auto late = [] { g_turn = nowSec(); }; if (u->wantSave) { u->wantSave = false; saveIt(); late(); } if (u->wantExport) { u->wantExport = false; if (u->expType != 3) exportIt(); else if (!ai) filmIt(); else { char nm[MAX_PATH] = ""; if (drive::given(nm, MAX_PATH, "export_video") > 0) g_filmTo = nm; } late(); } if (u->wantOpen) { u->wantOpen = false; openIt(); late(); } if (u->wantShow >= 0) { const int i = u->wantShow; u->wantShow = -1; showIt(i); late(); }
    if (u->wantWatch >= 0) { if (!ai) { const int i = u->wantWatch; u->wantWatch = -1; watch(i); late(); } else if (!drive::force) { if (lose()) drive::force = true; else u->wantWatch = -1; } } if (!ai && !g_filmTo.empty()) { filmIt(); late(); }
    if (u->wantRef) { u->wantRef = false; refIt(); late(); } if (!g_dropped.empty() && !ai) { takeDropped(); late(); } if (u->wantSculpt) { goSculpt(); late(); } }
// The same for an AI (drive.h): it holds the mouse and the keys, and the clock goes on by as much as it says
static bool visible() { return !g_quiet && !IsIconic(g_w); }
static void takeHands() {
    drive::Hands* h = drive::hands; h[0].press = [](float x, float y, int b) { g_pen = -1; if (!b) press({ x, y }, false); else if (b == 1) rightDown({ x, y }); else if (!U->cap && !U->live) { g_pan = true; g_panFrom = { x, y }; } }; h[0].move = [](float x, float y) { moved({ x, y }); };
    h[0].release = [](int b) { if (!b) released(); else if (b == 1) U->ruling = false; else g_pan = false; }; h[0].wheel = [](float x, float y, float n) { U->m = { x, y }; U->overPanel = U->over(U->m); turned(n); }; h[0].key = [](int k) { key((WPARAM)k, drive::ctrl); g_space = false; }; h[0].read = [] { U->list(); };
    h[0].turn = [](float dt, bool shown) { pump(); if (!g_run) drive::stop = true; if (dt <= 0) { U->build(); A->vk.setScreen(U->W, U->H); A->frame(.0002f, U->v, visible()); return; } paintTurn(drive::t, dt, shown, visible()); wants(); };
    h[1].turn = [](float dt, bool shown) { sculpt::turn(dt, shown); if (g_run && sculpt::wantsPaint()) goPaint(); }; }
#include "ai.h"
#include "aiserver.h"
#include "aichat.h"
#include "aiwin.h"
static void loopTurn() {
    pump(); if (!g_run) return; aiPoll(); aiWindow(); if (drive::leave) { drive::leave = false; PostMessageA(g_w, WM_CLOSE, 0, 0); } if (IsIconic(g_w)) { Sleep(30); g_turn = nowSec(); return; }
    if (g_sculpt) { sculptTurn(); if (g_run && R_) R_->tick(nowSec()); g_turn = nowSec(); return; }
    const double n = nowSec(); const float dt = (float)clampv(n - g_turn, .0005, .05); g_turn = n; paintTurn(n, dt, true, !g_quiet); wants(); if (g_run && R_ && !U->down && R_->tick(nowSec())) g_turn = nowSec();
}
#include "aitest.h"
int WINAPI WinMain(HINSTANCE hi, HINSTANCE, LPSTR cmd, int) {
    // "--mcp": an AI program started this to talk to the open ggcanvas through it. "--ai": opened by such a one
    const char* po = strstr(cmd, "--port="); const int port = po ? clampv(atoi(po + 7), 1024, 65535) : 0; if (strstr(cmd, "--mcp")) return runMcp(port ? port : aiSavedPort());
    const char* ta = strstr(cmd, "--test"); bool test = ta != 0; g_quiet = test; int group = test && ta[6] == '=' ? atoi(ta + 7) : -1;
    if (test) { CreateDirectoryA("test_results", 0); char lp[64] = "test_results/ggcanvas.log"; if (group >= 0) snprintf(lp, 64, "test_results/part%d.log", group); g_log = fopen(lp, "w"); if (!g_log) return 1;
        // "masters 1 4 6": those gallery paintings, up to three at the same time, each in a process of its own
        if (group == 340) { std::vector<HANDLE> run; int bad = 0; auto reap = [&]() { const DWORD k = WaitForMultipleObjects((DWORD)run.size(), run.data(), FALSE, INFINITE) - WAIT_OBJECT_0; DWORD x = 1; GetExitCodeProcess(run[k], &x); bad += x != 0; CloseHandle(run[k]); run.erase(run.begin() + k); }; for (int n = 1; n < 8; n++) { char k[4] = { ' ', (char)('0' + n), 0 }; if (!strstr(ta, k)) continue; if (run.size() > 2) reap(); char me[MAX_PATH], c[MAX_PATH + 100]; GetModuleFileNameA(0, me, MAX_PATH); snprintf(c, sizeof c, "\"%s\" --test=34%d%s%s%s", me, n, strstr(cmd, "plan") ? " --plan" : "", strstr(cmd, "film") ? " --film" : "", strstr(cmd, "coarse") ? " --coarse" : " --res=0.15"); STARTUPINFOA si = { sizeof si }; PROCESS_INFORMATION pi; if (CreateProcessA(0, c, 0, 0, FALSE, 0, 0, 0, &si, &pi)) { CloseHandle(pi.hThread); run.push_back(pi.hProcess); } else bad++; } while (!run.empty()) reap(); LOG(bad ? "%d PAINTINGS FAILED" : "PAINTINGS DONE", bad); fclose(g_log); return bad ? 1 : 0; }
        if (group < 0) { int bad = testAll(); fclose(g_log); return bad ? 1 : 0; } }
    // "--sculpt tools ui": the self-test of the sculpting mode alone
    g_hi = hi; if (const char* sc = strstr(cmd, "--sculpt")) return sculpt::test(hi, sc + 8) ? 1 : 0;
    typedef BOOL(WINAPI* DpiFn)(HANDLE); DpiFn dpi = (DpiFn)(void*)GetProcAddress(GetModuleHandleA("user32.dll"), "SetProcessDpiAwarenessContext"); if (dpi) dpi((HANDLE)-4);
    WNDCLASSA wc = {}; wc.style = CS_HREDRAW | CS_VREDRAW; wc.lpfnWndProc = proc; wc.hInstance = hi; wc.lpszClassName = "ggcanvas"; wc.hCursor = LoadCursorA(0, (LPCSTR)IDC_ARROW); RegisterClassA(&wc);
    RECT wa; SystemParametersInfoA(SPI_GETWORKAREA, 0, &wa, 0); RECT r = { 0, 0, 1600, 900 }; AdjustWindowRect(&r, WS_OVERLAPPEDWINDOW, FALSE); int w = r.right - r.left, h = r.bottom - r.top; bool big = w > wa.right - wa.left || h > wa.bottom - wa.top; w = tmin(w, (int)(wa.right - wa.left)); h = tmin(h, (int)(wa.bottom - wa.top));
    g_w = CreateWindowA("ggcanvas", "ggcanvas", WS_OVERLAPPEDWINDOW | WS_CLIPCHILDREN, wa.left + (wa.right - wa.left - w) / 2, wa.top + (wa.bottom - wa.top - h) / 2, w, h, 0, 0, hi, 0);
    App* a = new App; a->vk.check = test && group % 100 != 17 && group % 100 != 30 && (group < 341 || group > 346 || strstr(cmd, "--coarse")); const char* ra = strstr(cmd, "--res="); float mm = ra ? (float)atof(ra + 6) : 0; a->vk.want = mm > 0 ? .2f / clampv(mm, .01f, .5f) : strstr(cmd, "--coarse") ? 1.0f : strstr(cmd, "--fine") ? 2.0f : 0;
    // --dense: ordinary images, as on cards that cannot leave parts of one without memory; --cap=MB: graphics memory for the painting
    a->vk.noSparse = strstr(cmd, "--dense") != 0; if (const char* cap = strstr(cmd, "--cap=")) a->vk.capMB = tmax(64, atoi(cap + 6)); a->vk.init(g_w, hi); a->start(); UI* u = new UI(*a); u->scale(); A = a; U = u;
    if (test) {
        // a crash in a test should say where it was, not just end the log
        SetUnhandledExceptionFilter([](EXCEPTION_POINTERS* e) -> LONG { MEMORYSTATUSEX ms = { sizeof ms }; GlobalMemoryStatusEx(&ms); LOG(" FAIL  crashed: code %08lx, %llu MB of memory left, at ggcanvas.exe+%llx", e->ExceptionRecord->ExceptionCode, (unsigned long long)(ms.ullAvailPageFile >> 20), (unsigned long long)((char*)e->ExceptionRecord->ExceptionAddress - (char*)GetModuleHandleA(0))); return EXCEPTION_EXECUTE_HANDLER; });
        Test t(*a, *u); int f = 0; if (group == 52) { testModes(t); f = t.fails; } else if (group % 100 == 53 || group % 100 == 54) { testAi(t, group % 100 == 54); f = t.fails; } else if (group == 347) { testGallery(t); f = t.fails; if (a->vk.complaints) { LOG(" FAIL  Vulkan validation complained"); f = 1; } } else if (group > 340 && group < 347) { Masters m(t); m.planOnly = strstr(cmd, "--plan") != 0; m.film = strstr(cmd, "--film") != 0; m.paint(group - 340); f = t.fails; if (a->vk.complaints) { LOG(" FAIL  Vulkan validation complained"); f = 1; } } else if (group % 100 == 50) { Rainforest(t).draw(group == 250); f = t.fails; if (a->vk.complaints) { LOG(" FAIL  Vulkan validation complained"); f = 1; } } else if (group == 51) { Rainforest(t).trial(); f = t.fails; } else if (group == 44) { Study(t).draw(); f = t.fails; if (a->vk.complaints) { LOG(" FAIL  Vulkan validation complained"); f = 1; } } else if (group == 15 || group == 22) { a->testing = true; if (group == 15) Demo(t).paint(); else Evening(t).paint(); f = t.fails; if (a->vk.complaints) { LOG(" FAIL  Vulkan validation complained"); f = 1; } } else f = t.go(group % 100); fclose(g_log); vkDeviceWaitIdle(a->vk.dev); ExitProcess(f ? 1 : 0); }
    RECT c; GetClientRect(g_w, &c); u->W = c.right; u->H = c.bottom; ShowWindow(g_w, big ? SW_SHOWMAXIMIZED : SW_SHOW); u->say("F1 lists the controls"); DragAcceptFiles(g_w, TRUE);
    char pd[MAX_PATH + 64]; folder(pd, "paintings"); R_ = new Rescue(*a); const bool left = R_->start(pd, nowSec()); for (int i = 0; i < 2; i++) { u->build(); a->vk.setScreen(u->W, u->H); a->frame(.001f, u->v, true); } if (left) comeBack();
    aiStart(strstr(cmd, "--ai") != 0, port); g_turn = nowSec(); while (g_run) loopTurn();
    aiEnd(); R_->done(); vkDeviceWaitIdle(a->vk.dev); ExitProcess(0);
}
