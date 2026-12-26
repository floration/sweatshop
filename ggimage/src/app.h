// The viewer: what each mouse button does, zoom steps, and how big the window is.
#pragma once
#include "image.h"
#include "screen.h"
#ifdef _WIN32
#include "windows/window.h"
#else
#include "linux/window.h"
#endif

const double MAX_ZOOM = 64;
const int MIN_SIDE = 32;             // zooming out stops when the longer side gets this small

// ---- zoom steps

// Lanczos3: four notches double the size, always passing exactly through 100% and "fits the screen"
inline double nextZoom(double z, int dir, double fit, double lowest) {
    double best = 0;
    auto consider = [&](double s) {
        if (dir > 0 ? s > z * 1.000001 && (!best || s < best) : s < z / 1.000001 && s > best) best = s;
    };
    for (int k = -80; k <= 24; k++) {
        double s = std::pow(2.0, k / 4.0);
        if (k != 0 && std::fabs(std::log2(s / fit)) < 0.06) continue;  // no tiny hop next to the fitting size
        consider(s);
    }
    consider(fit);
    if (!best) return z;
    if (dir > 0) return std::max(z, std::min(best, MAX_ZOOM));
    return std::min(z, std::max(best, lowest));
}

// Pixel perfect: 3 means 3x, 1 means 1x, -3 means 1/3. There is no 0, -1 or anything in between
inline double stepZoom(int s) { return s > 0 ? s : 1.0 / -s; }
inline int nearestStep(double z) {
    if (z >= 1) return (int)std::floor(z + 0.5);
    int n = (int)std::floor(1 / z + 0.5);
    return n <= 1 ? 1 : -n;
}
inline int nextStep(int s, int dir) {
    if (dir > 0) return s == -2 ? 1 : s + 1;
    return s == 1 ? -2 : s - 1;
}

struct App : WindowEvents {
    mutable Window win;
    Loader loader;
    int index = -1;
    ImagePtr img;

    bool pixel = false;
    double zoom = 1;    // used by Lanczos3
    int step = 1;       // used by pixel perfect
    View view;
    int cw = 1, ch = 1; // client size

    Point home;                 // where the middle of the window belongs
    bool handSized = false;     // someone dragged the window's edge: leave its size alone until the next image
    bool placing = false, made = false;

    bool left = false, right = false, panning = false;
    Point down, panFrom;
    bool testing = false;
    Point testCursor;

    // ---- measures

    Point cursor() const { return testing ? testCursor : win.cursor(); }
    Size maxClient() const {
        Rect r = win.maximized(), f = win.frame();
        return {std::max(1, r.w() - f.w()), std::max(1, r.h() - f.h())};
    }
    double fitZoom() const {
        Size m = maxClient();
        return std::min(1.0, std::min((double)m.w / img->w, (double)m.h / img->h));
    }
    int fitStep() const {
        Size m = maxClient();
        int n = std::max((img->w + m.w - 1) / m.w, (img->h + m.h - 1) / m.h);
        return n <= 1 ? 1 : -n;
    }
    double lowestZoom() const { return std::min(fitZoom(), std::min(1.0, (double)MIN_SIDE / std::max(img->w, img->h))); }
    int lowestStep() const {
        int n = std::max(1, std::max(img->w, img->h) / MIN_SIDE);
        return std::min(fitStep(), n == 1 ? 1 : -n);
    }
    void measure() {
        if (pixel) {
            view.dw = step > 0 ? img->w * step : (img->w - step - 1) / -step;
            view.dh = step > 0 ? img->h * step : (img->h - step - 1) / -step;
        } else {
            view.dw = std::max(1, (int)std::floor(img->w * zoom + 0.5));
            view.dh = std::max(1, (int)std::floor(img->h * zoom + 0.5));
        }
    }
    bool canPan() const { return view.dw > cw || view.dh > ch; }

    // smaller than the window: in the middle. Bigger: never a gap at an edge
    void settleView() {
        auto axis = [](int o, int d, int c) { return d <= c ? (c - d) / 2 : std::max(c - d, std::min(0, o)); };
        view.ox = axis(view.ox, view.dw, cw);
        view.oy = axis(view.oy, view.dh, ch);
        win.redraw();
    }

    // ---- the window's size

    void readClient() {
        Size c = win.client();
        cw = c.w;
        ch = c.h;
    }

    // Makes the window as big as the image, at most as big as a maximized one. at = where the image's
    // top left corner should end up on screen, or null for the usual place.
    void fitWindow(const Point* at, bool keepCursorInside) {
        if (!win.stuck() && !(handSized && at)) {
            Size hi = maxClient(), lo = win.least;
            Size c = {std::min(hi.w, std::max(lo.w, view.dw)), std::min(hi.h, std::max(lo.h, view.dh))};
            Rect f = win.frame(), big = win.maximized(), work = win.work();
            int W = c.w + f.w(), H = c.h + f.h();
            int x = home.x - W / 2, y = home.y - H / 2;
            if (at) {
                Rect now = win.outer();
                x = view.dw <= c.w ? at->x + (view.dw - c.w) / 2 + f.l : (now.l + now.r - W) / 2;
                y = view.dh <= c.h ? at->y + (view.dh - c.h) / 2 + f.t : (now.t + now.b - H) / 2;
            }
            x = std::max(big.l, std::min(big.r - W, x));
            y = std::min(big.b - H, std::max(work.t, y));
            if (keepCursorInside) {  // or the next click would land on whatever is behind the window
                Point p = cursor();
                const int m = 6;
                int l = x - f.l, t = y - f.t;
                l = std::min(p.x - m, std::max(p.x + m - c.w, l));
                t = std::min(p.y - m, std::max(p.y + m - c.h, t));
                x = l + f.l;
                y = t + f.t;
            }
            placing = true;
            win.place({x, y, x + W, y + H});
            placing = false;
            readClient();
        }
        if (at) {
            Point o = win.origin();
            view.ox = at->x - o.x;
            view.oy = at->y - o.y;
        }
        settleView();
        title();
        win.redrawNow();
    }

    void title() {
        const std::string& path = loader.files[index];
        size_t cut = path.rfind(kSlash);
        std::string folder = path.substr(0, cut);
        while (!folder.empty() && folder.back() == kSlash) folder.pop_back();
        size_t up = folder.rfind(kSlash);
        folder = folder.empty() ? std::string(1, kSlash) : up == std::string::npos ? folder : folder.substr(up + 1);
        char rest[160], z[40];
        if (pixel && step < 0) snprintf(z, sizeof z, "1/%dx pixel perfect", -step);
        else if (pixel) snprintf(z, sizeof z, "%dx pixel perfect", step);
        else snprintf(z, sizeof z, zoom < 0.1 ? "%.1f%% lanczos3" : "%.0f%% lanczos3", zoom * 100);
        snprintf(rest, sizeof rest, ", image %d/%d, %dx%d, %s", index + 1, (int)loader.files.size(), img->w, img->h, z);
        win.title(path.substr(cut + 1) + " in " + folder + rest);
    }

    // ---- what the mouse does

    // Shows the first readable image from i on, going in direction dir. False if there is none
    bool show(int i, int dir, bool keepCursorInside) {
        int n = (int)loader.files.size();
        win.busy(true);
        ImagePtr found;
        for (int tries = 0; tries < n; tries++, i += dir) {
            i = ((i % n) + n) % n;
            if ((found = loader.get(i))) break;
        }
        win.busy(false);
        if (!found) return false;
        img = found;
        index = i;
        loader.settle(index, dir, *img);
        handSized = false;
        if (pixel) step = fitStep(); else zoom = fitZoom();
        measure();
        view.ox = view.oy = 0;
        fitWindow(nullptr, keepCursorInside);
        return true;
    }

    // Changes the size but keeps the spot under the pointer where it is
    template <class F> void rescale(F change) {
        Point o = win.origin(), p = cursor();
        double mx = std::max(0, std::min(cw, p.x - o.x)), my = std::max(0, std::min(ch, p.y - o.y));
        double fx = std::max(0.0, std::min(1.0, (mx - view.ox) / view.dw)), fy = std::max(0.0, std::min(1.0, (my - view.oy) / view.dh));
        change();
        measure();
        Point at = {(int)std::floor(o.x + mx - fx * view.dw + 0.5), (int)std::floor(o.y + my - fy * view.dh + 0.5)};
        fitWindow(&at, true);
    }
    // n notches at once are drawn only once
    void wheel(int n) override {
        if (left || !img) return;
        int dir = n > 0 ? 1 : -1, s = step;
        double z = zoom;
        for (n = std::min(200, std::abs(n)); n > 0; n--) {
            if (pixel) s = std::max(lowestStep(), std::min((int)MAX_ZOOM, nextStep(s, dir)));
            else z = nextZoom(z, dir, fitZoom(), lowestZoom());
        }
        if (s != step || z != zoom) rescale([&] { step = s; zoom = z; });
    }
    void toggleFilter() {
        rescale([&] {
            if (pixel) zoom = stepZoom(step);
            else step = std::max(lowestStep(), std::min((int)MAX_ZOOM, nearestStep(zoom)));
            pixel = !pixel;
        });
    }

    void press(Button b, Point p) override {
        if (!img) return;
        if (b == LeftButton) {
            left = true;
            panning = false;
            down = p;
            panFrom = {view.ox, view.oy};
        }
        if (b == RightButton) right = true;
        if (b == MiddleButton && !left) toggleFilter();
    }
    void drag(Point p) override {
        if (!left) return;
        int dx = p.x - down.x, dy = p.y - down.y;
        if (!panning && canPan() && std::max(std::abs(dx), std::abs(dy)) > 5) {
            panning = true;
            win.grabbing(true);
        }
        if (!panning) return;
        view.ox = panFrom.x + dx;
        view.oy = panFrom.y + dy;
        settleView();
        win.redrawNow();
    }
    void release(Button b, Point) override {
        if (b == LeftButton) {
            bool click = left && !panning;
            cancel();
            if (click) show(index + 1, 1, true);
        }
        if (b == RightButton) {
            if (right && !left) show(index - 1, -1, true);
            right = false;
        }
    }
    void cancel() override {
        if (panning) win.grabbing(false);
        left = panning = false;
    }

    // ---- what happens to the window

    void resized() override {
        readClient();
        if (img && !placing) settleView();
    }
    void moved(bool sizeToo) override {
        Rect r = win.outer();
        home = {(r.l + r.r) / 2, (r.t + r.b) / 2};
        if (sizeToo) handSized = true;
    }
    void refit() override {         // back to the size of the image being shown now
        if (!img) return;
        handSized = false;
        fitWindow(nullptr, false);
    }
    void paint(const Target& t) override {
        try {
            if (!img) std::fill(t.px, t.px + (size_t)t.w * t.h, BACKGROUND);
            else if (pixel) drawPixels(*img, view, step, t);
            else if (view.dw == img->w && view.dh == img->h) drawPixels(*img, view, 1, t);  // 100%: Lanczos changes nothing
            else drawLanczos(*img, view, t);
        } catch (const std::bad_alloc&) {}
    }

    // Not visible yet
    bool create(bool maximized = false) {
        if (!win.create(this, maximized)) return false;
        double s = win.scale();
        win.least = {(int)(200 * s + 0.5), (int)(120 * s + 0.5)};
        Rect r = win.work();
        home = {(r.l + r.r) / 2, (r.t + r.b) / 2};
        readClient();
        return made = true;
    }
    // Empty when that worked, otherwise what to tell
    std::string open(const std::string& folder) {
        std::vector<std::string> list = listImages(folder);
        if (list.empty()) return "There are no images in that folder.";
        loader.open(std::move(list));
        if (!made && !create()) return "The window could not be opened.";
        return show(0, 1, false) ? "" : "None of the images in that folder could be opened.";
    }
};
