// Self test: makes a folder of images, then sends mouse messages to the real window, which stays hidden.
// Results in test_results\. build.bat runs it when obj\autotest exists.
#include "../src/app.h"
#include <cstdio>

static FILE* logFile;
static int failures;
#define SAY(...) do { fprintf(logFile, __VA_ARGS__); fputc('\n', logFile); fflush(logFile); } while (0)
#define CHECK(c, ...) do { bool ok_ = (c); if (!ok_) failures++; fprintf(logFile, ok_ ? "ok    " : "WRONG "); SAY(__VA_ARGS__); } while (0)

static bool save(const std::wstring& path, const uint32_t* px, int w, int h, bool jpg = false, int orientation = 0) {
    Com<IWICImagingFactory> f;
    Com<IWICStream> s;
    Com<IWICBitmapEncoder> e;
    Com<IWICBitmapFrameEncode> fr;
    Com<IWICBitmap> bmp;
    if (FAILED(makeFactory(f)) || FAILED(f->CreateStream(s.put())) || FAILED(s->InitializeFromFilename(path.c_str(), GENERIC_WRITE))) return false;
    if (FAILED(f->CreateEncoder(jpg ? GUID_ContainerFormatJpeg : GUID_ContainerFormatPng, nullptr, e.put()))) return false;
    e->Initialize(s.p, WICBitmapEncoderNoCache);
    if (FAILED(e->CreateNewFrame(fr.put(), nullptr)) || FAILED(fr->Initialize(nullptr))) return false;
    fr->SetSize(w, h);
    WICPixelFormatGUID pf = jpg ? GUID_WICPixelFormat24bppBGR : GUID_WICPixelFormat32bppBGRA;
    fr->SetPixelFormat(&pf);
    if (orientation) {
        Com<IWICMetadataQueryWriter> q;
        PROPVARIANT v;
        PropVariantInit(&v);
        v.vt = VT_UI2;
        v.uiVal = (USHORT)orientation;
        if (FAILED(fr->GetMetadataQueryWriter(q.put())) || FAILED(q->SetMetadataByName(L"/app1/ifd/{ushort=274}", &v))) return false;
    }
    if (FAILED(f->CreateBitmapFromMemory(w, h, GUID_WICPixelFormat32bppBGRA, w * 4, w * 4 * h, (BYTE*)px, bmp.put()))) return false;
    return SUCCEEDED(fr->WriteSource(bmp.p, nullptr)) && SUCCEEDED(fr->Commit()) && SUCCEEDED(e->Commit());
}

template <class F> static std::vector<uint32_t> paint(int w, int h, F f) {
    std::vector<uint32_t> p((size_t)w * h);
    for (int y = 0; y < h; y++) for (int x = 0; x < w; x++) p[(size_t)y * w + x] = f(x, y);
    return p;
}
static uint32_t gray(double v) {
    uint32_t g = (uint32_t)std::max(0.0, std::min(255.0, v + 0.5));
    return 0xff000000 | g << 16 | g << 8 | g;
}

static App app;
static void picture(const wchar_t* name) {
    app.render();
    save(std::wstring(L"test_results\\") + name, app.bits, app.bw, app.bh);
}
static double ms() {
    LARGE_INTEGER c, f;
    QueryPerformanceCounter(&c);
    QueryPerformanceFrequency(&f);
    return c.QuadPart * 1000.0 / f.QuadPart;
}
static POINT origin() {
    POINT o = {0, 0};
    ClientToScreen(app.wnd, &o);
    return o;
}
static void pointAt(int x, int y) {
    POINT o = origin();
    app.testCursor = {o.x + x, o.y + y};
}
static LPARAM here() {
    POINT o = origin();
    return MAKELPARAM(app.testCursor.x - o.x, app.testCursor.y - o.y);
}
static bool cursorInside() {
    POINT o = origin(), p = app.testCursor;
    return p.x >= o.x && p.y >= o.y && p.x < o.x + app.cw && p.y < o.y + app.ch;
}
static void clickL() { SendMessageW(app.wnd, WM_LBUTTONDOWN, 0, here()); SendMessageW(app.wnd, WM_LBUTTONUP, 0, here()); }
static void clickR() { SendMessageW(app.wnd, WM_RBUTTONDOWN, 0, here()); SendMessageW(app.wnd, WM_RBUTTONUP, 0, here()); }
static void clickM() { SendMessageW(app.wnd, WM_MBUTTONDOWN, 0, here()); }
static void wheel(int n) { SendMessageW(app.wnd, WM_MOUSEWHEEL, MAKEWPARAM(0, (WORD)(short)(n * 120)), 0); }
static std::wstring shown() { return PathFindFileNameW(app.loader.files[app.index].c_str()); }

int WINAPI wWinMain(HINSTANCE, HINSTANCE, PWSTR, int) {
    SetProcessDpiAwarenessContext(DPI_AWARENESS_CONTEXT_PER_MONITOR_AWARE_V2);
    CoInitializeEx(nullptr, COINIT_APARTMENTTHREADED);
    CreateDirectoryW(L"test_results", nullptr);
    CreateDirectoryW(L"obj\\images", nullptr);
    logFile = _wfopen(L"test_results\\test.log", L"w");
    if (!logFile) return 1;

    // 1 pixel art, 2 photo-like, 3 broken, 10 huge, 11 transparent, 12 sideways photo
    auto art = paint(48, 32, [](int x, int y) {
        int dx = x - 24, dy = y - 16, r = dx * dx + dy * dy;
        if (r < 150) return (abs(dx) == 4 && dy > -6 && dy < 0) || (dy == 5 && abs(dx) < 6) ? 0xff201018u : 0xffffc030u;
        return (x ^ y) & 4 ? 0xff3050a0u : 0xff284080u;
    });
    auto photo = paint(700, 400, [](int x, int y) {
        double d = std::hypot(x - 350.0, y - 200.0);
        uint32_t v = (uint32_t)(127 + 120 * std::sin(d * d / 400));
        return 0xff000000 | v << 16 | (uint32_t)(x * 255 / 700) << 8 | (uint32_t)(y * 255 / 400);
    });
    auto huge = paint(7000, 5000, [](int x, int y) {
        double dx = x - 3500.0, dy = y - 2500.0;
        return gray(127.5 + 127 * std::cos((dx * dx + dy * dy) * 3.14159265 / 8600));
    });
    auto glass = paint(300, 300, [](int x, int y) {
        double d = std::hypot(x - 150.0, y - 150.0);
        return d < 80 ? 0xffe04040u : d < 140 ? 0x8040c0ffu : 0u;
    });
    auto side = paint(400, 200, [](int x, int y) { return x < 200 ? (y < 100 ? 0xffff0000u : 0xff00ff00u) : (y < 100 ? 0xff0000ffu : 0xffffffffu); });
    bool wrote = save(L"obj\\images\\1.png", art.data(), 48, 32) & save(L"obj\\images\\2.png", photo.data(), 700, 400) &
                 save(L"obj\\images\\10.png", huge.data(), 7000, 5000) & save(L"obj\\images\\11.png", glass.data(), 300, 300) &
                 save(L"obj\\images\\12.jpg", side.data(), 400, 200, true, 6);
    for (const wchar_t* n : {L"obj\\images\\3.png", L"obj\\images\\notes.txt"})
        if (FILE* b = _wfopen(n, L"wb")) { fputs("not an image", b); fclose(b); }
    CHECK(wrote, "test images written");

    // Lanczos3 against the plain textbook formula
    {
        Image im;
        im.w = 37; im.h = 29;
        im.px.reset(new uint32_t[37 * 29]);
        srand(5);
        for (int i = 0; i < 37 * 29; i++) im.px[i] = 0xff000000 | (rand() & 255) << 16 | (rand() & 255) << 8 | (rand() & 255);
        for (int dw : {11, 53, 200}) {
            int dh = dw * 29 / 37, worst = 0;
            std::vector<uint32_t> out((size_t)dw * dh);
            View v;
            v.dw = dw; v.dh = dh;
            drawLanczos(im, v, {out.data(), dw, dh});
            double rx = 37.0 / dw, ry = 29.0 / dh, sx = std::max(1.0, rx), sy = std::max(1.0, ry);
            for (int y = 0; y < dh; y++) for (int x = 0; x < dw; x++) {
                double cx = (x + .5) * rx - .5, cy = (y + .5) * ry - .5, sum[3] = {}, total = 0;
                for (int j = (int)floor(cy - 3 * sy); j <= cy + 3 * sy; j++) for (int i = (int)floor(cx - 3 * sx); i <= cx + 3 * sx; i++) {
                    double k = lanczos3((i - cx) / sx) * lanczos3((j - cy) / sy);
                    uint32_t p = im.px[(size_t)std::max(0, std::min(28, j)) * 37 + std::max(0, std::min(36, i))];
                    for (int c = 0; c < 3; c++) sum[c] += k * (p >> c * 8 & 255);
                    total += k;
                }
                for (int c = 0; c < 3; c++) {
                    double want = std::max(0.0, std::min(255.0, sum[c] / total));
                    worst = std::max(worst, (int)std::ceil(std::fabs(want - (int)(out[(size_t)y * dw + x] >> c * 8 & 255)) - 0.51));
                }
            }
            CHECK(worst <= 0, "lanczos3 37 -> %d matches the formula (off by %d)", dw, worst);
        }
    }

    // the measured size of a maximized window against a really maximized (hidden) one
    app.testing = true;
    GetCursorPos(&app.testCursor);
    {
        App big;
        big.testing = true;
        big.testCursor = app.testCursor;
        big.create(WS_MAXIMIZE);
        SIZE m = big.maxClient();
        CHECK(IsZoomed(big.wnd) && big.cw == m.cx && big.ch == m.cy, "maximized client is %d x %d, computed %d x %d", big.cw, big.ch, (int)m.cx, (int)m.cy);
        SetWindowLongPtrW(big.wnd, GWLP_USERDATA, 0);
        DestroyWindow(big.wnd);
    }

    app.loader.files = listImages(L"obj\\images");
    CHECK(app.loader.files.size() == 6, "found %d image files, notes.txt is not one", (int)app.loader.files.size());
    app.create();
    CHECK(app.show(0, 1, false) && shown() == L"1.png", "opens with 1.png");
    SIZE m = app.maxClient(), lo = app.minClient();
    CHECK(app.zoom == 1 && app.cw == lo.cx && app.ch == lo.cy, "tiny image: 100%%, window at its minimum %d x %d", app.cw, app.ch);

    pointAt(app.cw / 2, app.ch / 2);
    clickR();
    CHECK(shown() == L"2.png" && app.cw == 700 && app.ch == 400, "right click: 2.png, window %d x %d", app.cw, app.ch);
    wchar_t bar[300] = L"";
    GetWindowTextW(app.wnd, bar, 300);
    CHECK(!wcscmp(bar, L"2.png in images, image 2/6, 700x400, 100% lanczos3"), "title bar: %ls", bar);
    app.render();
    CHECK(!memcmp(app.bits, photo.data(), photo.size() * 4), "at 100%% every pixel is the file's");
    pointAt(690, 390);
    clickR();
    CHECK(shown() == L"10.png", "right click: skips the broken 3.png, 10 comes after 2");
    CHECK((app.cw == m.cx || app.ch == m.cy) && app.cw <= m.cx && app.ch <= m.cy && app.view.dw == app.cw && app.view.dh == app.ch,
          "huge image: %.2f%%, window %d x %d = image %d x %d, maximized is %d x %d", app.zoom * 100, app.cw, app.ch, app.view.dw, app.view.dh, (int)m.cx, (int)m.cy);
    double t = ms();
    picture(L"1_huge_fit.png");
    t = ms();
    for (int i = 0; i < 5; i++) { app.dirty = true; app.render(); }
    SAY("      35 megapixels to the window: %.1f ms", (ms() - t) / 5);
    clickR();
    CHECK(shown() == L"11.png" && app.cw == 300 && app.ch == 300 && cursorInside(), "window shrinks to 300 x 300 and the pointer is still in it");
    picture(L"2_transparent.png");
    clickR();
    app.render();
    uint32_t c0 = app.bits[50 * app.bw + 50], c1 = app.bits[50 * app.bw + 150], c2 = app.bits[350 * app.bw + 50];
    CHECK(app.cw == 200 && app.ch == 400 && (c0 >> 8 & 255) > 200 && (c0 >> 16 & 255) < 60 && (c1 >> 16 & 255) > 200 && (c1 >> 8 & 255) < 60 && (c2 & 255) > 200 && (c2 >> 8 & 255) > 200,
          "sideways photo stands upright, %d x %d", app.cw, app.ch);
    clickR();
    CHECK(shown() == L"1.png", "after the last comes the first");
    clickL();
    CHECK(shown() == L"12.jpg", "left click goes back");
    clickL(); clickL(); clickL();
    CHECK(shown() == L"2.png", "and back over the broken one");

    // zooming with Lanczos3
    pointAt(200, 100);
    std::string steps;
    char buf[80];
    int freeSteps = 0;
    for (int i = 0; i < 26; i++) {
        double ux = ((here() & 0xffff) - app.view.ox) / (double)app.view.dw;
        int before = app.view.dw;
        wheel(1);
        double now = ((here() & 0xffff) - app.view.ox) / (double)app.view.dw;
        // at the edge of the screen or of the image it has to give way
        bool free = app.view.dw != before && app.view.ox < 0 && app.view.ox > app.cw - app.view.dw;
        if (free) freeSteps++;
        if (free && std::fabs(now - ux) * app.view.dw > 1.5) CHECK(false, "the spot under the pointer moved %.1f px at %.0f%%", (now - ux) * app.view.dw, app.zoom * 100);
        if (i < 9) { snprintf(buf, 80, " %.0f", app.zoom * 100); steps += buf; }
        if (i == 3) CHECK(app.zoom == 2, "four notches = 200%%");
        if (i == 6) {
            app.render();
            t = ms();
            for (int k = 0; k < 5; k++) { app.dirty = true; app.render(); }
            SAY("      %d x %d window at %.0f%%: %.1f ms", app.cw, app.ch, app.zoom * 100, (ms() - t) / 5);
            picture(L"3_lanczos_336.png");
        }
    }
    SAY("      zoom in:%s", steps.c_str());
    CHECK(freeSteps > 5, "%d zoom steps away from any edge to check the pointer's spot on", freeSteps);
    CHECK(app.zoom == 64, "stops at %.0fx", app.zoom);
    for (int i = 0; i < 24; i++) wheel(-1);
    CHECK(app.zoom == 1 && app.cw == 700 && app.ch == 400, "back at exactly 100%%, window %d x %d", app.cw, app.ch);
    steps.clear();
    for (int i = 0; i < 30; i++) { wheel(-1); if (i < 9) { snprintf(buf, 80, " %.1f", app.zoom * 100); steps += buf; } }
    SAY("      zoom out:%s, stops at %d x %d", steps.c_str(), app.view.dw, app.view.dh);
    CHECK(cursorInside(), "pointer still in the window");

    // pixel perfect
    clickR(); clickL();
    pointAt(app.cw / 2, app.ch / 2);
    for (int i = 0; i < 6; i++) wheel(1);
    double was = app.zoom;
    clickM();
    CHECK(app.pixel && app.step == 3, "middle click at %.0f%% goes to %dx", was * 100, app.step);
    wheel(1);
    CHECK(app.step == 4, "wheel up: 4x");
    clickM();
    CHECK(!app.pixel && app.zoom == 4, "middle click again: lanczos3 at %.0f%%", app.zoom * 100);
    clickM();
    for (int i = 0; i < 4; i++) wheel(-1);
    CHECK(app.step == -2 && app.view.dw == 350, "wheel down 4: 1/%dx", -app.step);
    clickL();
    CHECK(shown() == L"1.png" && app.step == 1, "previous image opens at 1x");
    pointAt(app.cw / 2, app.ch / 2);
    for (int i = 0; i < 11; i++) wheel(1);
    app.render();
    bool exact = app.step == 12 && app.cw == 576 && app.ch == 384;
    for (int y = 0; y < app.ch && exact; y++) for (int x = 0; x < app.cw; x++) if (app.bits[y * app.bw + x] != art[(y / 12) * 48 + x / 12]) { exact = false; break; }
    CHECK(exact, "12x: every pixel is an exact 12 x 12 square, window %d x %d", app.cw, app.ch);
    picture(L"4_pixel_12x.png");
    clickR(); clickR();
    CHECK(shown() == L"10.png" && app.step < -1 && app.view.dw <= m.cx && app.view.dh <= m.cy && 7000 / (-app.step - 1) > 0 &&
          ((7000 - app.step - 2) / (-app.step - 1) > m.cx || (5000 - app.step - 2) / (-app.step - 1) > m.cy), "huge image pixel perfect: 1/%dx is the biggest that fits", -app.step);
    clickM();

    // dragging
    for (int i = 0; i < 6; i++) wheel(1);
    pointAt(400, 300);
    View v = app.view;
    int at = app.index;
    LPARAM a = here();
    SendMessageW(app.wnd, WM_LBUTTONDOWN, 0, a);
    SendMessageW(app.wnd, WM_MOUSEMOVE, 0, MAKELPARAM(360, 280));
    SendMessageW(app.wnd, WM_LBUTTONUP, 0, MAKELPARAM(360, 280));
    CHECK(app.view.ox == v.ox - 40 && app.view.oy == v.oy - 20 && app.index == at, "dragging moves a zoomed image and is not a click");

    SAY(failures ? "%d WRONG" : "all fine (%d wrong)", failures);
    fclose(logFile);
    ExitProcess(failures ? 1 : 0);
}
