// tracks.h - how the wires of the node board run when they are not curved: at right angles (Manhattan), or with corners cut at 45 degrees
// like the lines on a subway map. They go round the nodes, and wires out of different nodes keep apart from each other. Included by editor.h.
#pragma once
#include <algorithm>
#include <queue>

namespace tracks {
enum { CURVED, MANHATTAN, SUBWAY, STYLES };
static const char* const NAMES[STYLES] = { "Curved", "Manhattan", "Subway" };
struct Pt {
    float x, y;
};
typedef std::vector<Pt> Path;
struct Box {
    float x0, y0, x1, y1;
};
struct Seg { // level or upright, its lower end first
    Pt a, b;
    int net; // the node it comes out of
    bool level;
};
static const float STUB = 7, LANE = 5, PAD = 3, NEAR_ = 3.5f; // on the board, where a node is 152 wide and rows are 14 apart

static Path clean(const Path& p) { // no points twice, none in the middle of a straight line
    Path o;
    for (Pt q : p) {
        if (!o.empty() && fabsf(o.back().x - q.x) < .01f && fabsf(o.back().y - q.y) < .01f) continue;
        if (o.size() > 1) {
            const Pt a = o[o.size() - 2], b = o.back();
            if ((fabsf(a.x - b.x) < .01f && fabsf(b.x - q.x) < .01f) || (fabsf(a.y - b.y) < .01f && fabsf(b.y - q.y) < .01f)) o.pop_back();
        }
        o.push_back(q);
    }
    return o;
}
static bool cuts(Pt a, Pt b, const Box& q, float pad) { // does a straight line go through it?
    float t0 = 0, t1 = 1;
    const float from[2] = { a.x, a.y }, d[2] = { b.x - a.x, b.y - a.y }, lo[2] = { q.x0 - pad, q.y0 - pad }, hi[2] = { q.x1 + pad, q.y1 + pad };
    for (int i = 0; i < 2; i++) {
        if (fabsf(d[i]) < 1e-5f) {
            if (from[i] <= lo[i] || from[i] >= hi[i]) return false;
            continue;
        }
        const float u = (lo[i] - from[i]) / d[i], v = (hi[i] - from[i]) / d[i];
        t0 = tmax(t0, tmin(u, v)), t1 = tmin(t1, tmax(u, v));
    }
    return t0 < t1;
}

struct Router {
    std::vector<Box> boxes; // one for each node
    std::vector<Seg> laid;

    // What is wrong with it, as a length. It stops counting past most
    float cost(const Pt* p, int n, int net, int from, int to, float sum, float most) const {
        for (int i = 0; i + 1 < n; i++) {
            const Pt a = p[i], b = p[i + 1];
            const bool level = fabsf(a.y - b.y) < .01f;
            if (level && fabsf(a.x - b.x) < .01f) continue;
            const float x0 = tmin(a.x, b.x), x1 = tmax(a.x, b.x), y0 = tmin(a.y, b.y), y1 = tmax(a.y, b.y);
            for (int k = 0; k < (int)boxes.size(); k++) {
                if ((!i && k == from) || (i + 2 == n && k == to)) continue; // it starts at that one and ends at this one
                const Box& q = boxes[k];
                if (x1 > q.x0 - PAD && x0 < q.x1 + PAD && y1 > q.y0 - PAD && y0 < q.y1 + PAD) sum += 2000;
            }
            if (sum >= most) return sum;
            for (const Seg& s : laid) {
                if (s.level != level) { // they cross
                    const float x = level ? s.a.x : x0, y = level ? y0 : s.a.y;
                    if (s.net != net && (level ? x > x0 && x < x1 && y > s.a.y && y < s.b.y : y > y0 && y < y1 && x > s.a.x && x < s.b.x)) sum += 9;
                    continue;
                }
                const float off = level ? fabsf(s.a.y - y0) : fabsf(s.a.x - x0), both = level ? tmin(x1, s.b.x) - tmax(x0, s.a.x) : tmin(y1, s.b.y) - tmax(y0, s.a.y);
                if (off < NEAR_ && both > 1 && (s.net != net || off > .1f)) sum += 40 + both * 1.5f;
            }
            if (sum >= most) return sum;
        }
        return sum;
    }
    // ---- the streets between the nodes, for whatever has to turn more often than that
    std::vector<float> xs, ys_;
    std::vector<char> shutX, shutY;         // from a crossing to the next one right of it, and below it
    std::vector<std::pair<int, int>> onX, onY; // how many wires run there, and which was the last
    int cell(int x, int y) const { return y * (int)xs.size() + x; }
    void prepare() {
        auto sorted = [](std::vector<float>& v) {
            std::sort(v.begin(), v.end());
            std::vector<float> o;
            for (float f : v)
                if (o.empty() || f - o.back() > 2) o.push_back(f);
            v.swap(o);
        };
        xs.clear(), ys_.clear();
        for (const Box& q : boxes) xs.push_back(q.x0 - 10), xs.push_back(q.x1 + 10), ys_.push_back(q.y0 - 7), ys_.push_back(q.y1 + 7);
        sorted(xs), sorted(ys_);
        const size_t n = xs.size() * ys_.size();
        shutX.assign(n, 0), shutY.assign(n, 0);
        onX.assign(n, std::make_pair(0, -1)), onY.assign(n, std::make_pair(0, -1));
        for (const Box& q : boxes) {
            for (int y = (int)(std::upper_bound(ys_.begin(), ys_.end(), q.y0 - PAD) - ys_.begin()); y < (int)ys_.size() && ys_[y] < q.y1 + PAD; y++)
                for (int x = 0; x + 1 < (int)xs.size() && xs[x] < q.x1 + PAD; x++)
                    if (xs[x + 1] > q.x0 - PAD) shutX[cell(x, y)] = 1;
            for (int x = (int)(std::upper_bound(xs.begin(), xs.end(), q.x0 - PAD) - xs.begin()); x < (int)xs.size() && xs[x] < q.x1 + PAD; x++)
                for (int y = 0; y + 1 < (int)ys_.size() && ys_[y] < q.y1 + PAD; y++)
                    if (ys_[y + 1] > q.y0 - PAD) shutY[cell(x, y)] = 1;
        }
    }
    bool open_(Pt a, Pt b, int but) const {
        for (int k = 0; k < (int)boxes.size(); k++)
            if (k != but && cuts(a, b, boxes[k], PAD)) return false;
        return true;
    }
    Path through(Pt a, Pt b, int net, int from, int to) const { // the shortest way through the streets, or nothing
        const int nx = (int)xs.size(), ny = (int)ys_.size(), n = nx * ny;
        const float TURN = 12;
        struct At {
            float guess;
            int state;
            bool operator<(const At& o) const { return guess > o.guess; }
        };
        std::vector<float> far_(n * 2, 1e9f), left(n, 1e9f); // two states each: it came along, or it came up or down. left: from there to the end
        std::vector<int> back(n * 2, -1);
        std::priority_queue<At> q;
        auto guess = [&](int c) { return fabsf(xs[c % nx] - b.x) + fabsf(ys_[c / nx] - b.y); };
        for (int e = 0; e < 2; e++) { // from its dot along to a street, and up or down that to the first crossing
            const Pt d = e ? b : a;
            const int row = (int)(std::lower_bound(ys_.begin(), ys_.end(), d.y) - ys_.begin());
            for (int x = 0; x < nx; x++) {
                const float run = e ? d.x - xs[x] : xs[x] - d.x;
                if (run < STUB || run > 700 || !open_(d, { xs[x], d.y }, e ? to : from)) continue;
                for (int y = row - 1; y <= row; y++) {
                    if (y < 0 || y >= ny || !open_({ xs[x], d.y }, { xs[x], ys_[y] }, -1)) continue;
                    const float l = run + fabsf(ys_[y] - d.y) + TURN;
                    const int c = cell(x, y);
                    if (e) left[c] = tmin(left[c], l);
                    else if (l < far_[c * 2 + 1]) far_[c * 2 + 1] = l, q.push({ l + guess(c), c * 2 + 1 });
                }
            }
        }
        float best = 1e9f;
        int end = -1;
        while (!q.empty() && q.top().guess < best) {
            const At t = q.top();
            q.pop();
            const int c = t.state / 2, up = t.state & 1, x = c % nx, y = c / nx;
            const float so = far_[t.state];
            if (t.guess > so + guess(c) + .01f) continue;
            if (left[c] < 1e8f && so + left[c] + (up ? 0 : TURN) < best) best = so + left[c] + (up ? 0 : TURN), end = t.state;
            for (int k = 0; k < 4; k++) {
                const int x1 = x + (k == 0) - (k == 1), y1 = y + (k == 2) - (k == 3), way = k > 1;
                if (x1 < 0 || y1 < 0 || x1 >= nx || y1 >= ny) continue;
                const int e = cell(tmin(x, x1), tmin(y, y1)), c1 = cell(x1, y1);
                if ((way ? shutY : shutX)[e]) continue;
                const std::pair<int, int> on = (way ? onY : onX)[e];
                const int others = on.first - (on.second == net);
                const float l = way ? fabsf(ys_[y1] - ys_[y]) : fabsf(xs[x1] - xs[x]), sum = so + l * (1 + .15f * others + (others > 2 ? 1.5f : 0)) + (way != up ? TURN : 0);
                if (sum < far_[c1 * 2 + way]) far_[c1 * 2 + way] = sum, back[c1 * 2 + way] = t.state, q.push({ sum + guess(c1), c1 * 2 + way });
            }
        }
        if (end < 0) return Path();
        Path p;
        for (int s = end; s >= 0; s = back[s]) p.push_back({ xs[s / 2 % nx], ys_[s / 2 / nx] });
        std::reverse(p.begin(), p.end());
        // the shortest way from the last crossing to the dot
        const Pt z = p.back(), f = p.front();
        p.insert(p.begin(), { f.x, a.y }), p.insert(p.begin(), a);
        p.push_back({ z.x, b.y }), p.push_back(b);
        p = clean(p);
        // everything between the ends can move over a little, to where nothing else runs
        const int m = (int)p.size();
        float now = cost(p.data(), m, net, from, to, 0, 1e9f);
        for (int i = 1; i + 2 < m && now > 0; i++) {
            const bool level = fabsf(p[i].y - p[i + 1].y) < .01f;
            const Pt u = p[i], v = p[i + 1];
            Pt gu = u, gv = v;
            for (int k = 1; k < 9; k++) {
                const float by = (k + 1) / 2 * (k & 1 ? 3.6f : -3.6f);
                Pt &s = p[i], &t = p[i + 1];
                s = u, t = v;
                (level ? s.y : s.x) += by, (level ? t.y : t.x) += by;
                if (p[1].x < a.x + 5 || p[m - 2].x > b.x - 5) continue;
                const float c = cost(p.data(), m, net, from, to, 0, now);
                if (c < now) now = c, gu = s, gv = t;
            }
            p[i] = gu, p[i + 1] = gv;
        }
        return p;
    }
    float price(const Path& p, int net, int from, int to) const {
        float l = 12.0f * p.size();
        for (size_t i = 0; i + 1 < p.size(); i++) l += fabsf(p[i + 1].x - p[i].x) + fabsf(p[i + 1].y - p[i].y);
        return cost(p.data(), (int)p.size(), net, from, to, l, 1e9f);
    }
    // from and to can be -1: the mouse
    Path route(Pt a, Pt b, int net, int from, int to) const {
        const Path p = simple(a, b, net, from, to);
        if (xs.empty() || cost(p.data(), (int)p.size(), net, from, to, 0, 1e9f) < 90) return p;
        const Path q = through(a, b, net, from, to);
        return q.size() > 1 && price(q, net, from, to) < price(p, net, from, to) ? q : p;
    }
    // Along, up or down, along, up or down, along: any of those can be nothing
    Path simple(Pt a, Pt b, int net, int from, int to) const {
        static const float OUT_[8] = { 24, 19, 29, 14, 34, 9, 39, STUB };
        std::vector<float> ys = { b.y, a.y };
        const float lo = tmin(a.x, b.x) - 40, hi = tmax(a.x, b.x) + 40;
        for (const Box& q : boxes)
            if (q.x1 > lo && q.x0 < hi)
                for (int k = 0; k < 4; k++) ys.push_back(q.y0 - 7 - k * LANE), ys.push_back(q.y1 + 7 + k * LANE);
        auto way = [&](float y) { return fabsf(y - a.y) + fabsf(y - b.y); };
        std::stable_sort(ys.begin() + 2, ys.end(), [&](float p, float q) { return way(p) < way(q); });
        if (ys.size() > 18) ys.resize(18); // the nearest ways round
        if (b.x > a.x && b.x - a.x < 2 * STUB + 1) { // so near that only a step in the middle fits
            const float m = (a.x + b.x) * .5f;
            return clean({ a, { m, a.y }, { m, b.y }, b });
        }
        float best = 1e9f;
        Pt got[6] = { a, a, a, b, b, b };
        for (size_t i = 0; i < ys.size(); i++) {
            const float y = ys[i];
            if (way(y) >= best) {
                if (i > 1) break;
                continue;
            }
            const bool up = fabsf(y - a.y) > .01f, down = fabsf(y - b.y) > .01f;
            for (int e = 0; e < 8; e++) {
                if (!up && e) break; // it does not turn there
                const float xa = a.x + (up ? OUT_[e] : STUB);
                for (int f = 0; f < 8; f++) {
                    if (!down && f) break;
                    const float xb = b.x - (down ? OUT_[f] : STUB);
                    if (xb < xa && !(up && down)) continue; // back over itself
                    const float sum = xa - a.x + way(y) + fabsf(xb - xa) + b.x - xb + 24 * (up + down);
                    if (sum >= best) continue;
                    const Pt p[6] = { a, { xa, a.y }, { xa, y }, { xb, y }, { xb, b.y }, b };
                    const float c = cost(p, 6, net, from, to, sum, best);
                    if (c < best) best = c, std::copy(p, p + 6, got);
                }
            }
        }
        return clean(Path(got, got + 6));
    }
    void lay(const Path& p, int net) {
        for (size_t i = 0; i + 1 < p.size(); i++) {
            Seg s = { p[i], p[i + 1], net, fabsf(p[i].y - p[i + 1].y) < .01f };
            if (s.level ? s.a.x > s.b.x : s.a.y > s.b.y) std::swap(s.a, s.b);
            laid.push_back(s);
            const std::vector<float>&over = s.level ? ys_ : xs, &along = s.level ? xs : ys_;
            const float at = s.level ? s.a.y : s.a.x, lo = s.level ? s.a.x : s.a.y, hi = s.level ? s.b.x : s.b.y;
            for (int o = (int)(std::lower_bound(over.begin(), over.end(), at - 6) - over.begin()); o < (int)over.size() && over[o] < at + 6; o++)
                for (int k = tmax(0, (int)(std::upper_bound(along.begin(), along.end(), lo) - along.begin()) - 1); k + 1 < (int)along.size() && along[k] < hi; k++) {
                    std::pair<int, int>& n = s.level ? onX[cell(k, o)] : onY[cell(o, k)];
                    if (n.second != net) n.first++, n.second = net;
                }
        }
    }
    Path cut(const Path& p) const { // the corners go, as far as there is room
        Path o;
        const int n = (int)p.size();
        auto length = [&](int i) { return fabsf(p[i + 1].x - p[i].x) + fabsf(p[i + 1].y - p[i].y); };
        for (int i = 0; i < n; i++) {
            if (!i || i == n - 1) {
                o.push_back(p[i]);
                continue;
            }
            const float before = length(i - 1), after = length(i);
            float c = tmin(60.0f, tmin(i == 1 ? before - 5 : before * .5f, i == n - 2 ? after - 5 : after * .5f));
            Pt u = p[i], v = p[i];
            for (; c > 1; c *= .6f) {
                u = { p[i].x + (p[i - 1].x - p[i].x) * c / before, p[i].y + (p[i - 1].y - p[i].y) * c / before };
                v = { p[i].x + (p[i + 1].x - p[i].x) * c / after, p[i].y + (p[i + 1].y - p[i].y) * c / after };
                bool free_ = true;
                for (const Box& q : boxes) free_ = free_ && !cuts(u, v, q, 1);
                if (free_) break;
            }
            if (c > 1) o.push_back(u), o.push_back(v);
            else o.push_back(p[i]);
        }
        Path q; // two cuts that meet are one
        for (Pt e : o) {
            if (!q.empty() && fabsf(q.back().x - e.x) + fabsf(q.back().y - e.y) < .02f) continue;
            if (q.size() > 1) {
                const Pt a = q[q.size() - 2], b = q.back();
                const float ex = b.x - a.x, ey = b.y - a.y, fx = e.x - b.x, fy = e.y - b.y;
                if (fabsf(ex * fy - ey * fx) < .002f * sqrtf((ex * ex + ey * ey) * (fx * fx + fy * fy)) && ex * fx + ey * fy > 0) q.pop_back();
            }
            q.push_back(e);
        }
        return q;
    }
};
} // namespace tracks
