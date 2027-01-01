// Uses the real window the way a person would, only that nobody sees it. Pictures of it go to test_results\.
#pragma once
#include "exports.h"
#ifdef _WIN32
#include <shlobj.h>
#endif

static const wchar_t* const kCutOut = L"test_results\\clip_cut.mp4", * const kFitOut = L"test_results\\clip_0.23mb.mp4";

static void write(App& a, const wchar_t* s) { for (; *s; s++) SendMessageW(a.wnd, WM_CHAR, *s, 0); }
static void clickFit(App& a) { mouseDown(a, a.rFit.left + 5, a.rFit.midY()); mouseUp(a); }       // beside the number

static void limitField(App& a) {
    check(a.limit == 20000000 && a.limitText() == L"20", "the limit starts at 20 MB");
    auto enter = [&](const wchar_t* s, WPARAM key) {
        click(a, a.limitRect());
        write(a, s);
        press(a, key);
        return a.limitText();
    };
    check(enter(L"50", VK_RETURN) == L"50" && a.limit == 50000000, "typing replaces it (%ls)", a.limitText().c_str());
    check(enter(L"8", VK_ESCAPE) == L"50", "Esc leaves it");
    check(enter(L"0", VK_RETURN) == L"50" && enter(L"\b", VK_RETURN) == L"50", "nothing and zero leave it");
    check(enter(L"9x,5.\b\b\b10", VK_RETURN) == L"10", "Backspace, and only numbers go in (%ls)", a.limitText().c_str());
    check(enter(L"9,5", VK_RETURN) == L"9.5" && a.limit == 9500000, "a comma is a point (%ls)", a.limitText().c_str());

    int first = a.clip().first, last = a.clip().last, count = a.count();
    click(a, a.limitRect());
    for (WPARAM key : { (WPARAM)'I', (WPARAM)'O', (WPARAM)VK_SPACE, (WPARAM)VK_DELETE, (WPARAM)VK_LEFT }) press(a, key);
    check(a.count() == count && a.clip().first == first && a.clip().last == last && !a.player->playing && !a.saving, "shortcuts rest while typing");
    shot(a, L"test_results\\limit_all.png");
    write(a, L"100");
    shot(a, L"test_results\\limit_typing.png");
    click(a, a.blockRect(0));
    check(!a.typing && a.limitText() == L"100", "a click elsewhere takes the number (%ls)", a.limitText().c_str());
    shot(a, L"test_results\\limit.png");
}

static int shownNumber(App& a) { auto p = a.player->picture(); return p ? readNumber(*p) : -1; }
static int lineY(App& a) { return a.rLine.midY(); }
static void dragStart(App& a, int to) { mouseDown(a, a.xOf(a.clip().first) - 2, lineY(a)); mouseMove(a, a.xOf(to), lineY(a)); mouseUp(a); }
static void dragEnd(App& a, int to) { mouseDown(a, a.xOf(a.clip().last + 1) + 2, lineY(a)); mouseMove(a, a.xOf(to + 1), lineY(a)); mouseUp(a); }

// plays until it stops, by itself or after ten seconds
struct Played { double sec = 0, longestGap = 0; int pictures = 0; std::string clips; };
static Played play(App& a) {
    Played r;
    double start = msNow(), before = start;
    int seen = -1, active = -1;
    press(a, VK_SPACE);
    waitFor([&] {
        if (a.active != active) { active = a.active; r.clips += std::to_string(active); }
        auto p = a.player->picture();
        int id = p ? a.active * 1000 + p->frame : -1;
        if (id >= 0 && id != seen) {
            r.longestGap = std::max(r.longestGap, msNow() - before);
            before = msNow();
            seen = id;
            r.pictures++;
        }
        return !a.player->playing;
    }, 10000);
    r.sec = (msNow() - start) / 1000;
    return r;
}

static void turnWheel(App& a, int x, int y, int notches, bool ctrl) {
    POINT p = { x, y };
    ClientToScreen(a.wnd, &p);
    SendMessageW(a.wnd, WM_MOUSEWHEEL, MAKEWPARAM(ctrl ? MK_CONTROL : 0, notches * 120), MAKELPARAM(p.x, p.y));
}
// the scroll bar under it, Ctrl + wheel, and where the playhead is drawn
static void zoomedTimeline(App& a) {
    Clip& c = a.clip();
    const double l = c.viewL, r = c.viewR, width = r - l, all = c.movie->frames();
    int cur = c.cur, x = a.xOf(cur), y = a.rLineBar.midY();
    auto red = [&](int px) { return (a.g.px[(size_t)(a.rLine.top - 2) * a.W + px] & 0xffffff) == cRed; };
    a.render();
    check(red(x) && red(x + 2 * a.sc - 1) && !red(x - 1) && !red(x + 2 * a.sc), "the playhead begins where its frame begins");
    check(a.rLineBar.h() == a.rBar.h(), "both scroll bars are as thick (%d)", a.rLineBar.h());

    mouseDown(a, a.lineThumb().midX(), y);
    check(fabs(c.viewL - l) < .5, "taking hold of the bar moves nothing");
    mouseMove(a, -500, y);
    double left = c.viewL;
    mouseMove(a, a.W + 500, y);
    mouseUp(a);
    check(left == 0 && fabs(c.viewR - all) < 1e-6 && fabs(c.viewR - c.viewL - width) < 1e-6 && c.cur == cur, "it scrolls from end to end, the playhead stays (%.1f to %.1f)", left, c.viewR);

    for (int over : { a.rLine.midY(), y }) {
        a.view(50, width);
        turnWheel(a, 400, over, -1, true);
        double right = c.viewL;
        turnWheel(a, 400, over, 1, true);
        check(right > 50 && fabs(c.viewL - 50) < 1e-6 && fabs(c.viewR - c.viewL - width) < 1e-6, "Ctrl and the wheel scroll it (50 to %.1f and back)", right);
    }
    a.view(0, all);
    turnWheel(a, 400, a.rLine.midY(), 1, true);
    check(c.viewL == 0 && c.viewR == all && a.spotAt(400, y) != App::hView, "all of it in view: no bar, nothing to scroll");
    a.view(l, width);
}

static void oneClip(App& a) {
    say("window");
#ifdef _WIN32
    wchar_t face[64] = L"";
    GetTextFaceW(a.g.dc, 64, face);
    check(!wcscmp(face, L"Nokia Cellphone FC"), "text is in %ls", face);
#endif
    check(!a.ticking, "the timer rests");
    shot(a, L"test_results\\empty.png");

    a.open(kClip);
    settle(a);
    if (!check(!a.empty() && !a.player->dead && a.player->picture(), "loads and shows a picture")) return;
    check(a.clip().thumb && readNumber(*a.clip().thumb) == 0, "the block has a picture of the first frame");
    int wrong = 0, jumps[] = { 100, 99, 98, 97, 60, 59, 0, 199, 198, 150, 3, 119, 120, 121, 61 };
    double t = msNow();
    for (int f : jumps) {
        a.go(f, App::Playhead);
        settle(a);
        wrong += shownNumber(a) != f;
    }
    check(!wrong, "shows the exact frame when jumping around (%d wrong, %.0f ms per jump)", wrong, (msNow() - t) / 15);

    dragStart(a, 47);
    dragEnd(a, 130);
    check(a.clip().first == 47 && a.clip().last == 130 && a.clip().cur == 130, "dragging the handles (%d to %d)", a.clip().first, a.clip().last);
    press(a, VK_LEFT);
    check(a.clip().last == 129, "arrow key nudges the handle (%d)", a.clip().last);
    settle(a);
    shot(a, L"test_results\\main.png");

    a.go(90, App::Playhead);
    settle(a);
    press(a, VK_SPACE);
    check(a.ticking, "the timer runs while it plays");
    press(a, VK_SPACE);
    a.go(90, App::Playhead);
    Played p = play(a);
    check(a.clip().cur == 129 && fabs(p.sec - 40 * kFrame) < .15 && p.pictures >= 34, "plays to the end mark (%.2f s, %d of 40 pictures)", p.sec, p.pictures);
    pump(20);
    check(!a.ticking, "and rests again");

    // 'I' on the frame that is already shown: the block still gets its picture
    a.go(60, App::Playhead);
    settle(a);
    press(a, 'I');
    check(a.clip().first == 60 && a.clip().thumb->frame == 60, "I sets the start and the block follows (%d, %d)", a.clip().first, a.clip().thumb->frame);
    a.go(47, App::Start);
    a.zoom(.1, a.xOf(130));
    a.go(129, App::End);
    settle(a);
    shot(a, L"test_results\\zoom.png");
    zoomedTimeline(a);

    DeleteFileW(kCutOut);
    DeleteFileW(kFitOut);
    press(a, VK_RETURN);
    settle(a);
    {
        Movie k;
        openMovie(k, kCutOut);
        check(k.frames() == 83, "exports next to the source (%d frames)", k.frames());
    }
    shot(a, L"test_results\\saved.png");
    limitField(a);
    click(a, a.limitRect());
    write(a, L"0.23");
    clickFit(a);        // takes the number and starts right away
    waitFor([&] { return !a.saving || a.job.permille >= 400; }, 5000);
    shot(a, L"test_results\\encoding.png");
    settle(a, 60000);
    {
        Movie k;
        openMovie(k, kFitOut);
        check(k.frames() == 83 &&fileSize(kFitOut) <= a.limit, "exports to the size that was typed (%d frames, %ls)", k.frames(), a.note.c_str());
    }
    shot(a, L"test_results\\fitted.png");
    DeleteFileW(kCutOut);
    DeleteFileW(kFitOut);

    SetWindowPos(a.wnd, 0, 0, 0, 700, 500, SWP_NOMOVE | SWP_NOZORDER | SWP_NOACTIVATE);
    settle(a);
    shot(a, L"test_results\\small.png");
}

static std::string order(App& a) {
    std::string s;
    for (auto& c : a.clips) s += std::to_string(c.first) + "-" + std::to_string(c.last) + " ";
    return s;
}
static void carry(App& a, int from, int toX) {
    Box4 r = a.blockRect(from);
    mouseDown(a, r.midX(), r.midY());
    mouseMove(a, r.midX() + 20, r.midY());
    mouseMove(a, toX, r.midY());
}

// add, crop each, reorder, play through, export
static void severalClips(App& a) {
    say("strip");
    a.clear();
    a.open({ std::wstring(kClip), std::wstring(kClip), std::wstring(kClip) });
    a.open(L"build.bat");
    settle(a);
    check(a.count() == 3 && a.active == 0 && a.bad && a.note.find(L"build.bat") == 0, "three clips and a file that is none (%d, %ls)", a.count(), a.note.c_str());

    Box4 add = a.addRect();
    check(add.left == a.blockRect(2).right + App::kGap * a.sc && a.spotAt(add.midX(), add.midY()) == App::hAdd, "the + is right after the last block");

    int marks[][2] = { { 53, 107 }, { 10, 40 }, { 150, 180 } };
    for (int i = 0; i < 3; i++) {
        click(a, a.blockRect(i));
        dragStart(a, marks[i][0]);
        dragEnd(a, marks[i][1]);
    }
    check(order(a) == "53-107 10-40 150-180 ", "each clip keeps its own start and end (%s)", order(a).c_str());
    click(a, a.blockRect(0));
    settle(a);
    check(a.clip().first == 53 && a.clip().last == 107 && shownNumber(a) == a.clip().cur, "selecting shows the clip (frame %d)", shownNumber(a));
    a.go(53, App::Start);
    settle(a);
    pump(20);
    check(readNumber(*a.clip().thumb) == 53, "block shows the start frame (%d)", readNumber(*a.clip().thumb));

    int target = a.blockRect(2).midX(), y = a.blockRect(0).midY();
    carry(a, 0, (a.blockRect(0).midX() + target) / 2);
    shot(a, L"test_results\\strip_drag.png");
    mouseMove(a, target, y);
    mouseUp(a);
    check(order(a) == "10-40 150-180 53-107 " && a.active == 2, "dragging a block reorders (%s, selected %d)", order(a).c_str(), a.active);
    settle(a);
    shot(a, L"test_results\\strip.png");

    a.select(0);
    a.go(10, App::Playhead);
    settle(a);
    Played p = play(a);
    double want = 117 * kFrame;
    check(p.clips == "012" && a.clip().cur == 107 && fabs(p.sec - want) < .3, "plays through all clips (%.2f s of %.2f, longest picture gap %.0f ms)", p.sec, want, p.longestGap);

    check(a.why.empty(), "will not re-encode");
    click(a, a.rExport);
    settle(a, 60000);
    {
        Movie k;
        std::string parts;
        if (openMovie(k, kCutOut)) {
            auto v = numbers(k);
            for (auto& q : k.parts) parts += std::to_string(v[q.first]) + "-" + std::to_string(v[q.last]) + " ";
        }
        check(parts == "10-40 150-180 53-107 ", "Export joins them in this order (%s, %ls)", parts.c_str(), a.note.c_str());
    }
    clickFit(a);
    settle(a, 60000);
    {
        Movie k;
        std::vector<int> v;
        if (openMovie(k, kFitOut)) v = numbers(k);
        check(v.size() == 117 && v[0] == 10 && v[31] == 150 && v[62] == 53 && v[116] == 107 && fileSize(kFitOut) <= a.limit, "Export to a size too (%d frames, %ls)", (int)v.size(), a.note.c_str());
    }
    a.clear();
    a.open(kCutOut);
    settle(a);
    std::string thumbs;
    for (auto& c : a.clips) thumbs += (c.thumb ? std::to_string(readNumber(*c.thumb)) : "none") + " ";
    check(thumbs == "10 150 53 ", "a joined file opens as its clips again, with their pictures (%s)", thumbs.c_str());
    shot(a, L"test_results\\strip_again.png");
    a.clear();
    DeleteFileW(kFitOut);
    DeleteFileW(kCutOut);
}

#ifdef _WIN32
// posts what Explorer posts when files are let go over the window
static void drop(App& a, const std::vector<std::wstring>& files, int x, int y) {
    std::wstring names;
    for (auto& f : files) {
        wchar_t full[MAX_PATH];
        GetFullPathNameW(f.c_str(), MAX_PATH, full, 0);
        names += full;
        names += L'\0';
    }
    names += L'\0';
    DROPFILES head = { sizeof head, { x, y }, FALSE, TRUE };
    HGLOBAL h = GlobalAlloc(GHND, sizeof head + names.size() * 2);
    char* to = (char*)GlobalLock(h);
    memcpy(to, &head, sizeof head);
    memcpy(to + sizeof head, names.data(), names.size() * 2);
    GlobalUnlock(h);
    PostMessageW(a.wnd, WM_DROPFILES, (WPARAM)h, 0);
    pump(50);
    settle(a);
}
static void droppedFiles(App& a) {
    say("drop");
    a.clear();
    drop(a, { kClip }, 300, 300);
    check(a.count() == 1 && a.player && a.player->picture(), "a file dropped on the empty window opens (%d)", a.count());
    drop(a, { kTall, kSmall }, 300, 300);
    check(a.count() == 3, "two more on the picture (%d)", a.count());
    drop(a, { kMkv }, a.blockRect(1).left, a.blockRect(1).midY());
    check(a.count() == 4 && a.clips[1].movie->mkv, "one between two blocks goes there (%d)", a.count());
    a.clear();
}
#endif

static void mixedClips(App& a) {
    for (auto p : { kClip, kSmall, kTall }) a.open(p);
    settle(a);
    a.open(kMkv, 1);
    settle(a);
    check(a.count() == 4 && a.clips[1].movie->mkv && a.active == 0 && !a.why.empty(), "inserts in between, warns: %ls", a.why.c_str());
    a.select(3);
    settle(a);
    a.hot = App::hBlock + 1;
    shot(a, L"test_results\\strip_mixed.png");
    click(a, a.crossRect(a.blockRect(1)));
    check(a.count() == 3 && !a.clips[1].movie->mkv && a.active == 2, "the x removes a block (%d left, selected %d)", a.count(), a.active);
    click(a, a.rExport);
    settle(a, 60000);
    {
        Movie k;
        bool ok = openMovie(k, kCutOut) && k.frames() == 380;
        Size s = ok ? shownSize(k.vt()) : Size();
        check(ok && s.w == 640 && s.h == 360, "different sizes get encoded (%d frames, %ls)", k.frames(), a.note.c_str());
    }
    shot(a, L"test_results\\strip_encoded.png");
    DeleteFileW(kCutOut);
    press(a, VK_DELETE);
    check(a.count() == 2 && a.active == 1, "Delete removes the selected one");
}

// ten blocks fill a 1280 window exactly, the eleventh brings the scroll bar
static void manyClips(App& a) {
    const int wide = a.blockRect(0).w();
    for (int i = 0; i < 8; i++) a.open(i % 3 ? kSmall : kTall);
    settle(a);
    shot(a, L"test_results\\strip_ten.png");
    check(a.W == 1280 && a.count() == 10 && !a.maxScroll() && a.blockRect(9).right == a.rStrip.right && a.addRect().right == a.W - a.blockRect(0).left, "ten blocks and the + fill the window exactly (%d wide)", wide);
    a.open(kClip);
    settle(a);
    shot(a, L"test_results\\strip_eleven.png");
    check(a.addRect().right == a.W - a.rStrip.left, "the + stays at the end when the strip is full");
    check(a.maxScroll() == a.pitch() && a.scroll == a.maxScroll() && a.blockRect(10).right == a.rStrip.right && a.blockRect(3).w() == wide, "the eleventh brings the scroll bar and is in sight");

    for (int i = 0; i < 4; i++) a.open(kSmall);
    settle(a);
    int y = a.rBar.midY();
    mouseDown(a, a.scrollThumb().left + 5, y);
    mouseMove(a, -500, y);
    int left = a.scroll;
    mouseMove(a, a.W + 500, y);
    int right = a.scroll;
    mouseUp(a);
    check(left == 0 && right == a.maxScroll() && right == 5 * a.pitch(), "the scroll bar goes from end to end (%d, %d)", left, right);

    POINT over = { 200, a.rStrip.top + 10 };
    ClientToScreen(a.wnd, &over);
    double zoom = a.clip().viewR - a.clip().viewL;
    SendMessageW(a.wnd, WM_MOUSEWHEEL, MAKEWPARAM(0, 120), MAKELPARAM(over.x, over.y));
    check(a.scroll == right - a.pitch() && a.clip().viewR - a.clip().viewL == zoom, "the wheel over the strip scrolls it");

    // carry the first block to the right edge and hold it there: the strip follows to the end
    a.scrollTo(0);
    click(a, a.blockRect(0));
    a.go(33, App::Start);
    carry(a, 0, a.rStrip.right - 4);
    waitFor([&] { return a.active == 14; }, 5000);
    shot(a, L"test_results\\strip_many.png");
    mouseUp(a);
    check(a.active == 14 && a.clip().first == 33 && a.scroll == a.maxScroll(), "a block carried to the edge scrolls along (now at %d)", a.active);
    a.select(0);
    check(a.scroll == 0, "selecting brings a block into sight");
    while (!a.empty()) press(a, VK_DELETE);
    check(!a.player, "empty again");
}

static void windowTest(const std::vector<const wchar_t*>& real) {
    static App a;
    a.mute = true;
    if (!check(a.create(false), "makes the window")) return;
    oneClip(a);
    for (auto r : real) {
        a.clear();
        a.open(r);
        settle(a);
        check(!a.empty() && !a.player->dead && a.player->picture(), "previews %ls (gpu %d)", r, a.empty() ? 0 : (int)a.player->onGpu);
    }
    shot(a, L"test_results\\real.png");

    RECT r = { 0, 0, 1280, 720 };
    AdjustWindowRect(&r, WS_OVERLAPPEDWINDOW, 0);
    SetWindowPos(a.wnd, 0, 0, 0, r.right - r.left, r.bottom - r.top, SWP_NOMOVE | SWP_NOZORDER | SWP_NOACTIVATE);
    severalClips(a);
#ifdef _WIN32
    droppedFiles(a);
#endif
    mixedClips(a);
    manyClips(a);
    a.open(L"build.bat");
    waitFor([&] { return idle(a); }, 5000);
    shot(a, L"test_results\\error.png");
    DestroyWindow(a.wnd);
}
