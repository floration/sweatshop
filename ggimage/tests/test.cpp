// Self test, a program of its own. Results in test_results/. build.bat runs it when obj\autotest exists.
// The words in obj\autotest say which parts: all, or some of formats real speed damage window
#include "formats.h"
#ifdef _WIN32
#include "window.h"
#else
#include "xwindow.h"
#endif

// Lanczos3 against the plain textbook formula
static void lanczos() {
    ImagePtr im = newImage(37, 29);
    srand(5);
    for (int i = 0; i < 37 * 29; i++) im->px[i] = 0xff000000 | (rand() & 255) << 16 | (rand() & 255) << 8 | (rand() & 255);
    for (int dw : {11, 53, 200}) {
        int dh = dw * 29 / 37, worst = 0;
        std::vector<uint32_t> out((size_t)dw * dh);
        View v;
        v.dw = dw; v.dh = dh;
        drawLanczos(*im, v, {out.data(), dw, dh});
        double rx = 37.0 / dw, ry = 29.0 / dh, sx = std::max(1.0, rx), sy = std::max(1.0, ry);
        for (int y = 0; y < dh; y++) for (int x = 0; x < dw; x++) {
            double cx = (x + .5) * rx - .5, cy = (y + .5) * ry - .5, sum[3] = {}, total = 0;
            for (int j = (int)floor(cy - 3 * sy); j <= cy + 3 * sy; j++) for (int i = (int)floor(cx - 3 * sx); i <= cx + 3 * sx; i++) {
                double k = lanczos3((i - cx) / sx) * lanczos3((j - cy) / sy);
                uint32_t p = im->px[(size_t)std::max(0, std::min(28, j)) * 37 + std::max(0, std::min(36, i))];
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
    // a part of a big picture in a big window, drawn by several threads: some of its pixels
    Pictures pics;
    ImagePtr photo = newImage(700, 400);
    memcpy(photo->px.get(), pics.photo.data(), pics.photo.size() * 4);
    for (double zoom : {3.3636, 0.4}) {
        const int W = 1500, H = 900;
        std::vector<uint32_t> out((size_t)W * H);
        View v;
        v.dw = (int)(700 * zoom); v.dh = (int)(400 * zoom);
        v.ox = zoom > 1 ? -500 : 40; v.oy = zoom > 1 ? -300 : 30;
        drawLanczos(*photo, v, {out.data(), W, H});
        int worst = 0, tried = 0;
        double rx = 700.0 / v.dw, ry = 400.0 / v.dh, sx = std::max(1.0, rx), sy = std::max(1.0, ry);
        for (int n = 0; n < 20000; n++) {
            int x = rand() % 32768 % W, y = rand() % 32768 % H, dx = x - v.ox, dy = y - v.oy;
            if (dx < 0 || dy < 0 || dx >= v.dw || dy >= v.dh) continue;
            tried++;
            double cx = (dx + .5) * rx - .5, cy = (dy + .5) * ry - .5, sum[3] = {}, total = 0;
            for (int j = (int)floor(cy - 3 * sy); j <= cy + 3 * sy; j++) for (int i = (int)floor(cx - 3 * sx); i <= cx + 3 * sx; i++) {
                double k = lanczos3((i - cx) / sx) * lanczos3((j - cy) / sy);
                uint32_t p = photo->px[(size_t)std::max(0, std::min(399, j)) * 700 + std::max(0, std::min(699, i))];
                for (int c = 0; c < 3; c++) sum[c] += k * (p >> c * 8 & 255);
                total += k;
            }
            for (int c = 0; c < 3; c++) worst = std::max(worst, (int)std::ceil(std::fabs(std::max(0.0, std::min(255.0, sum[c] / total)) - (int)(out[(size_t)y * W + x] >> c * 8 & 255)) - 0.51));
        }
        CHECK(worst <= 0 && tried > 100, "lanczos3 at %.0f%%: %d pixels match the formula (off by %d)", zoom * 100, tried, worst);
    }
}

static int test(std::string parts) {
    fs::create_directories("test_results");
    fs::create_directories("obj");
    bool window = parts.find("window") != parts.npos;
#ifdef _WIN32
    logFile = fopen("test_results/test.log", "w");
#else
    logFile = fopen(window ? "test_results/linux_window.log" : "test_results/linux.log", "w");
#endif
    if (!logFile) return 1;
    auto wants = [&](const char* p) { return parts.find("all") != parts.npos || parts.find(p) != parts.npos; };
    // on a thread like the ones that load ahead, on Linux their stack is small
    std::thread([&] {
        startThread();
        if (wants("formats")) { lanczos(); byHand(); references(); }
#ifdef _WIN32
        if (wants("real")) neighbors();
#endif
        if (wants("speed")) speed();
        if (wants("damage")) damage(parts.find("long") != parts.npos ? 40 : 3);
    }).join();
#ifdef _WIN32
    if (wants("window")) { WindowTest& w = *new WindowTest; w.run(); }
#else
    if (window) useWindow();
    else { oddNames(); otherPrograms(); }
#endif
    SAY(failures ? "%d WRONG" : "all fine (%d wrong)", failures);
    fclose(logFile);
    return failures ? 1 : 0;
}

int main(int argc, char** argv) {
#ifdef _WIN32
    SetProcessDpiAwarenessContext(DPI_AWARENESS_CONTEXT_PER_MONITOR_AWARE_V2);
    if (FAILED(CoInitializeEx(nullptr, COINIT_APARTMENTTHREADED))) return 1;
    ExitProcess(test(argc > 1 ? argv[1] : "all"));
#else
    _exit(test(argc > 1 ? argv[1] : "all"));
#endif
}
