// Windows: sends mouse messages to the real window, which stays hidden.
#pragma once
#include "common.h"

static bool saveJpeg(const wchar_t* path, const uint32_t* px, int w, int h, int orientation) {
    Com<IWICImagingFactory> f;
    Com<IWICStream> s;
    Com<IWICBitmapEncoder> e;
    Com<IWICBitmapFrameEncode> fr;
    Com<IWICBitmap> bmp;
    if (FAILED(makeFactory(f)) || FAILED(f->CreateStream(s.put())) || FAILED(s->InitializeFromFilename(path, GENERIC_WRITE))) return false;
    if (FAILED(f->CreateEncoder(GUID_ContainerFormatJpeg, nullptr, e.put()))) return false;
    e->Initialize(s.p, WICBitmapEncoderNoCache);
    if (FAILED(e->CreateNewFrame(fr.put(), nullptr)) || FAILED(fr->Initialize(nullptr))) return false;
    fr->SetSize(w, h);
    WICPixelFormatGUID pf = GUID_WICPixelFormat24bppBGR;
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

struct WindowTest {
    App& app = *new App;
    Target t = {};

    void draw() { if (app.win.canvas(t)) app.paint(t); }
    void picture(const char* name) { draw(); savePng(fs::path("test_results") / name, t.px, t.w, t.h); }
    void pointAt(int x, int y) { Point o = app.win.origin(); app.testCursor = {o.x + x, o.y + y}; }
    int hereX() { return app.testCursor.x - app.win.origin().x; }
    LPARAM here() { return MAKELPARAM(hereX(), app.testCursor.y - app.win.origin().y); }
    bool cursorInside() {
        Point o = app.win.origin(), p = app.testCursor;
        return p.x >= o.x && p.y >= o.y && p.x < o.x + app.cw && p.y < o.y + app.ch;
    }
    void send(UINT m, WPARAM w, LPARAM l) { SendMessageW(app.win.wnd, m, w, l); }
    void next() { send(WM_LBUTTONDOWN, 0, here()); send(WM_LBUTTONUP, 0, here()); }
    void back() { send(WM_RBUTTONDOWN, 0, here()); send(WM_RBUTTONUP, 0, here()); }
    void clickM() { send(WM_MBUTTONDOWN, 0, here()); }
    void wheel(int n) { send(WM_MOUSEWHEEL, MAKEWPARAM(0, (WORD)(short)(n * 120)), 0); }
    std::string shown() { const std::string& p = app.loader.files[app.index]; return p.substr(p.rfind(kSlash) + 1); }
    std::string bar() { wchar_t b[600] = L""; GetWindowTextW(app.win.wnd, b, 600); return narrow(b); }

    void run() {
        Pictures pics;
        auto side = paint(400, 200, [](int x, int y) { return x < 200 ? (y < 100 ? 0xffff0000u : 0xff00ff00u) : (y < 100 ? 0xff0000ffu : 0xffffffffu); });
        CHECK(pics.write() && saveJpeg(L"obj\\images\\12.jpg", side.data(), 400, 200, 6), "test images written");

        // the measured size of a maximized window against a really maximized (hidden) one
        app.testing = true;
        app.testCursor = app.win.cursor();
        {
            App& big = *new App;
            big.testing = true;
            big.testCursor = app.testCursor;
            big.create(true);
            Size m = big.maxClient();
            CHECK(IsZoomed(big.win.wnd) && big.cw == m.w && big.ch == m.h, "maximized client is %d x %d, computed %d x %d", big.cw, big.ch, m.w, m.h);
            SetWindowLongPtrW(big.win.wnd, GWLP_USERDATA, 0);
            DestroyWindow(big.win.wnd);
        }

        std::string problem = app.open("obj\\images");
        CHECK(problem.empty() && app.loader.files.size() == 6, "found %d image files, notes.txt is not one", (int)app.loader.files.size());
        if (!problem.empty()) return;
        CHECK(shown() == "1.png", "opens with 1.png");
        for (int big : {0, 1}) {
            // drawn on a color that is not in it
            int n = GetSystemMetricsForDpi(big ? SM_CXICON : SM_CXSMICON, GetDpiForWindow(app.win.wnd));
            HICON icon = (HICON)SendMessageW(app.win.wnd, WM_GETICON, big ? ICON_BIG : ICON_SMALL, 0);
            BITMAPINFO bi = {{sizeof(BITMAPINFOHEADER), n, -n, 1, 32}};
            void* bits = nullptr;
            HDC dc = CreateCompatibleDC(nullptr);
            HBITMAP bmp = CreateDIBSection(dc, &bi, DIB_RGB_COLORS, &bits, nullptr, 0);
            SelectObject(dc, bmp);
            std::fill((uint32_t*)bits, (uint32_t*)bits + n * n, 0xff00ffu);
            DrawIconEx(dc, 0, 0, icon, n, n, 0, nullptr, DI_NORMAL);
            GdiFlush();
            ImagePtr want = loadImage(big ? "icons\\32_02.png" : "icons\\16_02.png");
            int wrong = 0;
            bool native = want && want->w == n;
            if (native) for (int i = 0; i < n * n; i++) wrong += (((uint32_t*)bits)[i] & 0xffffff) != (want->px[i] >> 24 ? want->px[i] & 0xffffff : 0xff00ff);
            CHECK(icon && native && !wrong, "the %s icon is the picked one, %d x %d, %d pixels wrong", big ? "app's" : "title bar's", n, n, wrong);
            DeleteDC(dc);
            DeleteObject(bmp);
        }
        Size m = app.maxClient(), lo = app.win.least;
        CHECK(app.zoom == 1 && app.cw == lo.w && app.ch == lo.h, "tiny image: 100%%, window at its minimum %d x %d", app.cw, app.ch);

        pointAt(app.cw / 2, app.ch / 2);
        next();
        CHECK(shown() == "2.png" && app.cw == 700 && app.ch == 400, "left click:2.png, window %d x %d", app.cw, app.ch);
        CHECK(bar() == "2.png in images, image 2/6, 700x400, 100% lanczos3", "title bar: %s", bar().c_str());
        draw();
        CHECK(!memcmp(t.px, pics.photo.data(), pics.photo.size() * 4), "at 100%% every pixel is the file's");
        pointAt(690, 390);
        next();
        CHECK(shown() == "10.png", "left click:skips the broken 3.png, 10 comes after 2");
        CHECK((app.cw == m.w || app.ch == m.h) && app.cw <= m.w && app.ch <= m.h && app.view.dw == app.cw && app.view.dh == app.ch,
              "huge image: %.2f%%, window %d x %d = image %d x %d, maximized is %d x %d", app.zoom * 100, app.cw, app.ch, app.view.dw, app.view.dh, m.w, m.h);
        picture("1_huge_fit.png");
        double begin = ms();
        for (int i = 0; i < 5; i++) app.paint(t);
        SAY("      35 megapixels to the window: %.1f ms", (ms() - begin) / 5);
        next();
        CHECK(shown() == "11.png" && app.cw == 300 && app.ch == 300 && cursorInside(), "window shrinks to 300 x 300 and the pointer is still in it");
        picture("2_transparent.png");
        next();
        draw();
        uint32_t c0 = t.px[50 * t.w + 50], c1 = t.px[50 * t.w + 150], c2 = t.px[350 * t.w + 50];
        CHECK(app.cw == 200 && app.ch == 400 && (c0 >> 8 & 255) > 200 && (c0 >> 16 & 255) < 60 && (c1 >> 16 & 255) > 200 && (c1 >> 8 & 255) < 60 && (c2 & 255) > 200 && (c2 >> 8 & 255) > 200,
              "sideways photo stands upright, %d x %d", app.cw, app.ch);
        next();
        CHECK(shown() == "1.png", "after the last comes the first");
        back();
        CHECK(shown() == "12.jpg", "right click goes back");
        back(); back(); back();
        CHECK(shown() == "2.png", "and back over the broken one");

        // zooming with Lanczos3
        pointAt(200, 100);
        std::string steps;
        char buf[80];
        int freeSteps = 0;
        for (int i = 0; i < 26; i++) {
            double ux = (hereX() - app.view.ox) / (double)app.view.dw;
            int before = app.view.dw;
            wheel(1);
            double now = (hereX() - app.view.ox) / (double)app.view.dw;
            // at the edge of the screen or of the image it has to give way
            bool free = app.view.dw != before && app.view.ox < 0 && app.view.ox > app.cw - app.view.dw;
            if (free) freeSteps++;
            if (free && std::fabs(now - ux) * app.view.dw > 1.5) CHECK(false, "the spot under the pointer moved %.1f px at %.0f%%", (now - ux) * app.view.dw, app.zoom * 100);
            if (i < 9) { snprintf(buf, 80, " %.0f", app.zoom * 100); steps += buf; }
            if (i == 3) CHECK(app.zoom == 2, "four notches = 200%%");
            if (i == 6) {
                picture("3_lanczos_336.png");
                begin = ms();
                for (int k = 0; k < 5; k++) app.paint(t);
                SAY("      %d x %d window at %.0f%%: %.1f ms", app.cw, app.ch, app.zoom * 100, (ms() - begin) / 5);
            }
        }
        SAY("      zoom in:%s", steps.c_str());
        CHECK(freeSteps > 5, "%d zoom steps away from any edge to check the pointer's spot on", freeSteps);
        CHECK(app.zoom == 64, "stops at %.0fx", app.zoom);
        for (int i = 0; i < 24; i++) wheel(-1);
        CHECK(app.zoom == 1 && app.cw == 700 && app.ch == 400, "back at exactly 100%%, window %d x %d", app.cw, app.ch);
        wheel(4);
        CHECK(app.zoom == 2, "four notches in one message: %.0f%%", app.zoom * 100);
        wheel(-4);
        for (int i = 0; i < 4; i++) send(WM_MOUSEWHEEL, MAKEWPARAM(0, 30), 0);
        CHECK(app.zoom > 1.1 && app.zoom < 1.3, "four quarter notches are one: %.0f%%", app.zoom * 100);
        wheel(-1);
        steps.clear();
        for (int i = 0; i < 30; i++) { wheel(-1); if (i < 9) { snprintf(buf, 80, " %.1f", app.zoom * 100); steps += buf; } }
        SAY("      zoom out:%s, stops at %d x %d", steps.c_str(), app.view.dw, app.view.dh);
        CHECK(cursorInside(), "pointer still in the window");

        // pixel perfect
        next(); back();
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
        back();
        CHECK(shown() == "1.png" && app.step == 1, "previous image opens at 1x");
        pointAt(app.cw / 2, app.ch / 2);
        for (int i = 0; i < 11; i++) wheel(1);
        draw();
        bool exact = app.step == 12 && app.cw == 576 && app.ch == 384;
        for (int y = 0; y < app.ch && exact; y++) for (int x = 0; x < app.cw; x++) if (t.px[y * t.w + x] != pics.art[(y / 12) * 48 + x / 12]) { exact = false; break; }
        CHECK(exact, "12x: every pixel is an exact 12 x 12 square, window %d x %d", app.cw, app.ch);
        picture("4_pixel_12x.png");
        next(); next();
        CHECK(shown() == "10.png" && app.step < -1 && app.view.dw <= m.w && app.view.dh <= m.h && 
              ((7000 - app.step - 2) / (-app.step - 1) > m.w || (5000 - app.step - 2) / (-app.step - 1) > m.h), "huge image pixel perfect: 1/%dx is the biggest that fits", -app.step);
        clickM();

        // dragging
        for (int i = 0; i < 6; i++) wheel(1);
        pointAt(400, 300);
        View v = app.view;
        int at = app.index;
        send(WM_LBUTTONDOWN, 0, here());
        send(WM_MOUSEMOVE, 0, MAKELPARAM(360, 280));
        send(WM_LBUTTONUP, 0, MAKELPARAM(360, 280));
        CHECK(app.view.ox == v.ox - 40 && app.view.oy == v.oy - 20 && app.index == at, "dragging moves a zoomed image and is not a click");
        send(WM_LBUTTONDOWN, 0, here());
        ReleaseCapture();
        send(WM_LBUTTONUP, 0, here());
        CHECK(app.index == at, "a click that something else interrupts does nothing");
        send(WM_RBUTTONUP, 0, here());
        CHECK(app.index == at, "neither does letting go of a button pressed elsewhere");

        // an edge dragged by hand
        next();
        RECT r;
        GetWindowRect(app.win.wnd, &r);
        send(WM_ENTERSIZEMOVE, 0, 0);
        SetWindowPos(app.win.wnd, nullptr, r.left, r.top, r.right - r.left + 90, r.bottom - r.top + 50, SWP_NOZORDER | SWP_NOACTIVATE);
        send(WM_EXITSIZEMOVE, 0, 0);
        wheel(1);
        CHECK(app.cw == 390 && app.ch == 350, "a window sized by hand keeps its size when zooming: %d x %d", app.cw, app.ch);
        next();
        CHECK(app.cw == 200 && app.ch == 400, "until the next image: %d x %d", app.cw, app.ch);

        oddFolders();
        flood();
    }

    // names and folders that go wrong easily
    void oddFolders() {
        fs::path base = fs::absolute("obj/odd");
        std::error_code none;
        fs::remove_all(L"\\\\?\\" + base.wstring(), none);
        fs::create_directories(base / "empty");
        CHECK(app.open(narrow((base / "empty").wstring())) == "There are no images in that folder.", "an empty folder says so");
        CHECK(app.open(narrow((base / "missing").wstring())) == "There are no images in that folder.", "a folder that is gone too");
        fs::create_directories(base / "broken");
        for (const char* n : {"a.png", "b.jpg", "c.webp"}) writeFile(base / "broken" / n, "", 0);
        CHECK(app.open(narrow((base / "broken").wstring())) == "None of the images in that folder could be opened.", "a folder with nothing but empty files too");

        // Japanese, a face, half a face, a very long name in a very deep folder
        std::wstring deep = L"\\\\?\\" + base.wstring();
        for (int i = 0; i < 6; i++) { deep += L"\\" + std::wstring(60, L'a' + i); fs::create_directory(deep); }
        uint32_t red = 0xffff0000;
        std::vector<std::wstring> names = {L"\u6c34 \u5f69.png", L"\U0001f600.PNG", std::wstring(L"x\xd83d") + L"y.png", std::wstring(200, L'n') + L".png", L"no dot png", L".png", L"100% %s %n.png"};
        for (auto& n : names) savePng(deep + L"\\" + n, &red, 1, 1);
        std::string problem = app.open(narrow(deep.substr(4)));
        CHECK(problem.empty() && app.loader.files.size() == 6, "odd names in a folder of %d letters: %d of 6 found. %s", (int)deep.size(), (int)app.loader.files.size(), problem.c_str());
        int good = 0;
        std::set<std::string> bars;
        for (size_t i = 0; i < app.loader.files.size(); i++) { good += app.img && app.img->px[0] == red; bars.insert(bar()); next(); }
        CHECK(good == 6 && bars.size() == 6, "all of them open");
        CHECK(bars.count("100% %s %n.png in " + std::string(60, 'f') + ", image 2/6, 1x1, 100% lanczos3") || bars.count("100% %s %n.png in " + std::string(60, 'f') + ", image 3/6, 1x1, 100% lanczos3"), "percent signs in a name are only letters");

        // content that doesn't match the name, one single image, one that vanishes
        fs::create_directories(base / "one");
        savePng(base / "one" / "photo.jpg", &red, 1, 1);
        problem = app.open(narrow((base / "one").wstring()));
        next(); next(); back();
        CHECK(problem.empty() && app.index == 0 && app.img->px[0] == red, "a png called .jpg, and next and previous in a folder with one image");
        wheel(200);
        clickM();
        CHECK(app.view.dw == 64 && app.pixel, "a single pixel, 64 times as big");
        wheel(-200);
        clickM();
        savePng(base / "one" / "second.png", &red, 1, 1);
        problem = app.open(narrow((base / "one").wstring()));
        fs::remove_all(base / "one", none);
        app.loader.open(app.loader.files);
        next();
        CHECK(app.img && app.img->px[0] == red, "all files deleted meanwhile: the last image stays");

        // lines
        fs::create_directories(base / "lines");
        std::vector<uint32_t> line(100000, 0xff00ff00);
        savePng(base / "lines" / "1.png", line.data(), 100000, 1);
        savePng(base / "lines" / "2.png", line.data(), 1, 100000);
        problem = app.open(narrow((base / "lines").wstring()));
        for (int k = 0; k < 4; k++) {
            if (k == 2) clickM();
            draw();
            bool there = false;
            for (int i = 0; i < t.w * t.h; i++) there |= (t.px[i] & 0xff00ff) != (BACKGROUND & 0xff00ff);
            CHECK(problem.empty() && app.view.dw >= 1 && app.view.dh >= 1 && app.cw <= app.maxClient().w && app.ch <= app.maxClient().h && there, "a %d x %d line shows as %d x %d", app.img->w, app.img->h, app.view.dw, app.view.dh);
            next();
        }
        wheel(200); draw(); wheel(-200); draw();
        clickM();
        wheel(200); draw(); wheel(-200); draw();
    }

    // clicking through faster than anything can load
    void flood() {
        app.open("obj\\images");
        srand(1);
        double begin = ms(), worst = 0;
        for (int i = 0; i < 300; i++) {
            double a = ms();
            int k = rand() % 10;
            if (k < 4) next(); else if (k < 7) back(); else if (k < 9) wheel(rand() % 7 - 3); else clickM();
            worst = std::max(worst, ms() - a);
        }
        CHECK(app.img && app.view.dw > 0, "300 random clicks and notches in %.1f s, the slowest took %.0f ms", (ms() - begin) / 1000, worst);
    }
};
