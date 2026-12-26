// The exports that re-encode, to H.264 and AAC with the encoders of the system: "Export to 20 MB" (or any size),
// and Export for clips that can't be joined as they are.
// The encoder only roughly hits the bit rate it is asked for. So the finished file is measured, and encoded again with a
// corrected rate if it is too big or wastes room.
#pragma once
#include "cut.h"
#ifdef _WIN32
#include "encoder.h"
#else
#include "linux/encoder.h"
#endif

static const int64_t kDiscordLimit = 20000000;      // the default. 20.0 MB, whether a MB is counted as 1000 or 1024 KB

struct FitResult {
    Plan plan;
    int passes = 0;
    int64_t size = 0;
    bool copied = false, soundMissing = false;
    std::string log;
};

// ---------------------------------------------------------------- color

inline Color colorOf(const VideoDecoder& d, const Decoded& s) {
    const Track& t = d.t;
    Color c = d.color(s);
    // what the file itself says wins. 2 = unknown
    if (t.stsd.size() <= 24 + 78) return c;
    const uint8_t* entry = t.stsd.data() + 16;
    eachBox(entry + 8 + 78, entry + std::min<size_t>(rd32(entry), t.stsd.size() - 16), [&](const Box& b) {
        if (b.type != fcc("colr") || b.n < 10 || (rd32(b.p) != fcc("nclx") && rd32(b.p) != fcc("nclc"))) return;
        auto take = [&](int at, int& to) { int v = rd16(b.p + at); if (v && v != 2) to = v; };
        take(4, c.primaries);
        take(6, c.transfer);
        take(8, c.matrix);
        if (b.n >= 11 && VideoDecoder::kKeepsRange) c.full = b.p[10] >> 7;
    });
    return c;
}

// writes the color into the only sample entry of a freshly encoded track
inline void tagColor(Track& t, const Color& c) {
    if (t.stsd.size() < 24 + 78) return;
    Out o;
    o.put(t.stsd.data(), 24 + 78);
    eachBox(t.stsd.data() + 24 + 78, t.stsd.data() + t.stsd.size(), [&](const Box& b) { if (b.type != fcc("colr")) o.put(b.start, b.full); });
    o.box("colr", [&] { o.type("nclx"); o.u16(c.primaries); o.u16(c.transfer); o.u16(c.matrix); o.u8(c.full << 7); });
    wr32(&o.b[0], (uint32_t)o.b.size());
    wr32(&o.b[16], (uint32_t)o.b.size() - 16);
    t.stsd = o.b;
}

// from one clip's kind of YUV to another's
inline void recolor(uint8_t* nv, int w, int h, const Color& a, const Color& b) {
    struct Weights { double r, g, b; };
    auto weights = [](int matrix) {
        if (matrix == 1) return Weights{ .2126, .7152, .0722 };
        if (matrix == 9 || matrix == 10) return Weights{ .2627, .678, .0593 };
        return Weights{ .299, .587, .114 };
    };
    Weights p = weights(a.matrix), q = weights(b.matrix);
    if (p.r == q.r && a.full == b.full) return;
    double yIn = a.full ? 1 : 255 / 219., cIn = a.full ? 1 : 255 / 224., yOut = b.full ? 1 : 219 / 255., cOut = b.full ? 1 : 224 / 255.;
    int offIn = a.full ? 0 : 16, offOut = b.full ? 0 : 16;
    // what one step of U and V adds to red, green and blue, and from there to the new Y, U and V
    double rv = 2 * (1 - p.r), bu = 2 * (1 - p.b), gu = -bu * p.b / p.g, gv = -rv * p.r / p.g;
    double yu = q.b * bu + q.g * gu, yv = q.r * rv + q.g * gv;
    double uu = (bu - yu) / (2 * (1 - q.b)), uv = -yv / (2 * (1 - q.b)), vu = -yu / (2 * (1 - q.r)), vv = (rv - yv) / (2 * (1 - q.r));
    auto fixed = [](double v) { return (int)llround(v * 65536); };
    const int yy = fixed(yIn * yOut), c0 = fixed(yu * cIn * yOut), c1 = fixed(yv * cIn * yOut), base = fixed(offOut - offIn * yIn * yOut + .5);
    const int c2 = fixed(uu * cIn * cOut), c3 = fixed(uv * cIn * cOut), c4 = fixed(vu * cIn * cOut), c5 = fixed(vv * cIn * cOut), mid = fixed(128.5);
    auto byte = [](int v) { return (uint8_t)clamp(v >> 16, 0, 255); };
    uint8_t* chroma = nv + (size_t)w * h;
    for (int y = 0; y < h; y += 2) {
        uint8_t* top = nv + (size_t)y * w, * bottom = top + w, * c = chroma + (size_t)(y / 2) * w;
        for (int x = 0; x < w; x += 2) {
            int u = c[x] - 128, v = c[x + 1] - 128, add = c0 * u + c1 * v + base;
            for (uint8_t* l : { top + x, top + x + 1, bottom + x, bottom + x + 1 }) *l = byte(*l * yy + add);
            c[x] = byte(c2 * u + c3 * v + mid);
            c[x + 1] = byte(c4 * u + c5 * v + mid);
        }
    }
}

// ---------------------------------------------------------------- plan

inline int even(double v) { return std::max(64, (int)(v / 2 + .5) * 2); }

// limit 0: no size limit, as good as it gets
inline Plan planFit(const Clips& clips, int64_t limit) {
    Plan p;
    struct Shape { double w, h, sec; };
    std::vector<Shape> shapes;
    double frames = 0, sourceBits = 0;
    bool avc = true, sound = false;
    for (auto& c : clips) {
        const Track& v = c.m->vt();
        double sec = c.sec();
        p.sec += sec;
        frames += c.frames();
        sound |= c.m->sound >= 0;
        avc &= v.isAvc();
        for (int i = c.first; i <= c.last; i++) sourceBits += c.m->frame(i).size * 8.0;
        p.steps.push_back(std::max(1, (int)ceil(c.frames() / sec / (limit ? 61 : 121))));

        Size s = shownSize(v);
        auto same = std::find_if(shapes.begin(), shapes.end(), [&](const Shape& o) { return fabs(s.w / s.h / (o.w / o.h) - 1) < .01; });
        if (same == shapes.end()) { shapes.push_back({ s.w, s.h, sec }); continue; }
        same->sec += sec;
        if (s.w > same->w) { same->w = s.w; same->h = s.h; }
    }
    // the picture takes the shape most of the running time has
    Shape shape = shapes[0];
    for (auto& s : shapes) if (s.sec > shape.sec + 1e-6) shape = s;
    const double w = shape.w, h = shape.h;

    auto countFps = [&] {
        double kept = 0;
        for (size_t i = 0; i < clips.size(); i++) kept += (double)clips[i].frames() / p.steps[i];
        p.fps = kept / p.sec;
    };
    countFps();
    double sourceRate = sourceBits / p.sec, total = limit * 8.0 * .985 / p.sec;
    if (sound) p.soundRate = !limit ? 192000 : total < 900e3 ? 96000 : total < 2500e3 ? 128000 : 192000;
    p.cap = (int64_t)std::min(60e6, sourceRate * (avc ? 1.6 : 2.5) + 300e3);
    if (!limit) {
        double k = std::min(1.0, 4096 / std::max(w, h));
        p.w = even(w * k);
        p.h = even(h * k);
        p.rate = p.cap = (int64_t)std::min(80e6, std::max((double)p.cap, .15 * p.w * p.h * p.fps));
        return p;
    }
    p.rate = std::min(p.cap, (int64_t)(total - p.soundRate - p.fps * 16 * 8));     // 16 bytes a frame of file overhead

    // big pictures need bits: take the largest size that still looks fine, and give up 60 fps before going below 720
    double need = std::min(.05, sourceRate / (w * h * frames / p.sec) * .6), shortest = std::min(w, h);
    auto pickScale = [&] {
        double k = std::min(1.0, 2560 / std::max(w, h));
        for (int s : { 1440, 1080, 900, 720, 540, 480, 360, 240 }) {
            if (p.rate / (w * k * h * k * p.fps) >= need) break;
            if (s < shortest * k) k = s / shortest;
        }
        return k;
    };
    double k = pickScale();
    if (k * shortest < 700 && k < .99 && p.fps > 40) {
        for (size_t i = 0; i < clips.size(); i++) if (clips[i].frames() / clips[i].sec() / p.steps[i] > 40) p.steps[i] *= 2;
        countFps();
        k = pickScale();
    }
    p.w = even(w * k);
    p.h = even(h * k);
    return p;
}

// ---------------------------------------------------------------- one encoding run

// the pictures of one clip, in order
struct ClipPictures {
    const ClipRef c;
    VideoDecoder d;
    Decoded sample;
    int frame = -1;
    std::atomic<bool>& cancel;

    ClipPictures(const ClipRef& c, std::atomic<bool>& cancel) : c(c), d(*c.m), cancel(cancel) {}

    bool open() {
        if (!d.openAny()) return false;
        d.seekFrame(c.first);
        return true;
    }
    // Frame, End or Broken
    VideoDecoder::Step advance() {
        while (!cancel) {
            int place;
            auto r = d.step(sample, place);
            if (r == VideoDecoder::Broken) {
                if (frame >= 0 || !d.onGpu || !d.open(false)) return r;     // the graphics card can't do this one
                d.seekFrame(c.first);
            }
            if (r == VideoDecoder::End) return r;
            if (r != VideoDecoder::Frame) continue;
            int f = place - c.m->vt().firstShown;
            if (f > c.last) return VideoDecoder::End;
            if (f >= c.first) { frame = f; return r; }
        }
        return VideoDecoder::End;
    }
};

// the sound of all clips as one, at one rate. Clips without any are silent
struct SoundMix {
    const Clips& clips;
    const std::vector<double>& starts;      // when each clip begins, and at the end when all is over
    std::vector<std::unique_ptr<AudioDecoder>> decoders;
    int hz = 0;                             // 0 = no sound at all
    size_t clip = 0;
    int64_t pos = 0;
    std::vector<float> f;

    SoundMix(const Clips& c, const std::vector<double>& s, bool& missing) : clips(c), starts(s), decoders(c.size()) {
        for (size_t i = 0; i < c.size(); i++) {
            const Movie& m = *c[i].m;
            if (m.sound < 0) continue;
            std::unique_ptr<AudioDecoder> d(new AudioDecoder(m));
            if (!d->open()) { missing = true; continue; }
            d->seek(m.timeOf(c[i].first));
            hz = std::max(hz, d->rate == 44100 ? 44100 : 48000);
            decoders[i] = std::move(d);
        }
    }
    // encodes on until this time
    bool send(Encoder& e, double until) {
        auto at = [&](size_t i) { return (int64_t)llround(starts[i] * hz); };
        until = std::min(until, starts.back());
        while (hz && pos < at(clips.size()) && pos < until * hz) {
            while (clip + 1 < clips.size() && pos >= at(clip + 1)) clip++;
            int n = (int)std::min<int64_t>(1024, at(clip + 1) - pos);
            if (!e.send(e.sound, (size_t)n * 4, pos * 10000000 / hz, (int64_t)n * 10000000 / hz, [&](BYTE* p) { fill((int16_t*)p, n); return true; })) return false;
            pos += n;
        }
        return true;
    }

private:
    void fill(int16_t* o, int n) {
        AudioDecoder* d = decoders[clip].get();
        if (!d) { memset(o, 0, (size_t)n * 4); return; }
        int64_t in = pos - llround(starts[clip] * hz);
        double from = clips[clip].m->timeOf(clips[clip].first);
        auto pcm = [](float v) { return (int16_t)(clamp(v, -1.f, 1.f) * 32767); };
        if (d->rate == hz) {
            f.resize((size_t)n * 2);
            d->read(llround(from * hz) + in, n, f.data());
            for (int i = 0; i < n * 2; i++) o[i] = pcm(f[i]);
            return;
        }
        double step = (double)d->rate / hz, start = (from + (double)in / hz) * d->rate, whole = floor(start);
        int need = (int)(n * step) + 3;
        f.resize((size_t)need * 2);
        d->read((int64_t)whole, need, f.data());
        for (int i = 0; i < n; i++) {
            double at = start - whole + i * step;
            int j = (int)at;
            float u = (float)(at - j);
            for (int side = 0; side < 2; side++) o[i * 2 + side] = pcm(f[j * 2 + side] * (1 - u) + f[j * 2 + 2 + side] * u);
        }
    }
};

// Fits a clip's pictures onto the canvas: the whole of it, or centered with black around
struct Canvas {
    int w, h, innerW, innerH;
    bool recolorIt = false;
    Color from, to;
    std::vector<uint8_t> inner;

    Canvas(const Plan& p, const Track& v, bool onlyClip) : w(p.w), h(p.h), innerW(p.w), innerH(p.h) {
        Size s = shownSize(v);
        if (onlyClip || fabs(s.w / s.h * h / w - 1) < .01) return;
        double k = std::min(w / s.w, h / s.h);
        innerW = clamp((int)(s.w * k / 2 + .5) * 2, 2, w);
        innerH = clamp((int)(s.h * k / 2 + .5) * 2, 2, h);
    }
    bool draw(ClipPictures& c, uint8_t* out) {
        if (innerW == w && innerH == h) {
            if (!c.d.toEncoder(c.sample, w, h, out)) return false;
            if (recolorIt) recolor(out, w, h, from, to);
            return true;
        }
        inner.resize((size_t)innerW * innerH * 3 / 2);
        if (!c.d.toEncoder(c.sample, innerW, innerH, inner.data())) return false;
        recolor(inner.data(), innerW, innerH, from, to);
        size_t pixels = (size_t)w * h;
        memset(out, to.full ? 0 : 16, pixels);
        memset(out + pixels, 128, pixels / 2);
        int x = (w - innerW) / 4 * 2, y = (h - innerH) / 4 * 2;
        for (int i = 0; i < innerH; i++) memcpy(out + (size_t)(y + i) * w + x, &inner[(size_t)i * innerW], innerW);
        for (int i = 0; i < innerH / 2; i++) memcpy(out + pixels + (size_t)(y / 2 + i) * w + x, &inner[(size_t)(innerH + i) * innerW], innerW);
        return true;
    }
};

// All clips one after the other into a plain mp4. color: what the first clip has, the others are made to match
inline bool encodeRun(const Clips& clips, const Plan& p, const std::wstring& path, Color& color, bool& soundMissing, Job& job) {
    if (cantEncode()) return job.fail(cantEncode());
    auto cantDecode = [&](const Movie& m) {
        job.err = kDecoderName;
        job.err += clips.size() < 2 ? L" can't decode this video, so it can't be encoded either." : L" can't decode " + nameOf(m.path) + L", so it can't be encoded.";
        return false;
    };
    std::unique_ptr<ClipPictures> pics(new ClipPictures(clips[0], job.cancel));
    if (!pics->open()) return cantDecode(*clips[0].m);
    auto got = pics->advance();
    if (job.cancel) return job.fail(L"Canceled.");
    if (got != VideoDecoder::Frame) return cantDecode(*clips[0].m);
    color = colorOf(pics->d, pics->sample);

    std::vector<double> starts = { 0 };
    int total = 0, done = 0;
    for (auto& c : clips) { starts.push_back(starts.back() + c.sec()); total += c.frames(); }
    SoundMix sound(clips, starts, soundMissing);
    Encoder enc;
    if (!enc.open(path, p, color, sound.hz)) return job.fail(enc.err);

    const size_t bytes = (size_t)p.w * p.h * 3 / 2;
    for (size_t ci = 0; ci < clips.size(); ci++) {
        const ClipRef& c = clips[ci];
        const Movie& m = *c.m;
        if (ci) {
            pics.reset();           // the old decoder goes before the new one comes
            pics.reset(new ClipPictures(c, job.cancel));
            got = pics->open() ? pics->advance() : VideoDecoder::Broken;
        }
        Canvas canvas(p, m.vt(), clips.size() == 1);
        if (got == VideoDecoder::Frame) canvas.from = colorOf(pics->d, pics->sample);
        canvas.to = color;
        canvas.recolorIt = ci > 0;

        int64_t start = m.frame(c.first).pts;
        auto seconds = [&](int64_t pts) { return starts[ci] + m.vt().sec(pts - start); };
        bool any = false;
        for (; got == VideoDecoder::Frame; got = pics->advance()) {
            int f = pics->frame;
            job.permille = (int)((done + f - c.first + 1) * 990ll / total);
            if ((f - c.first) % p.steps[ci]) continue;
            double at = seconds(m.frame(f).pts);
            int64_t time = llround(at * 1e7), end = llround(seconds(m.frameEnd(std::min(c.last, f + p.steps[ci] - 1))) * 1e7);
            if (!sound.send(enc, at + .2) || !enc.send(enc.video, bytes, time, end - time, [&](BYTE* o) { return canvas.draw(*pics, o); })) return job.fail(L"Encoding failed.");
            any = true;
        }
        if (job.cancel) return job.fail(L"Canceled.");
        if (got == VideoDecoder::Broken || !any) return clips.size() > 1 ? cantDecode(m) : job.fail(L"Part of this video can't be decoded.");
        done += c.frames();
    }
    pics.reset();
    if (!sound.send(enc, 1e30) || !enc.finish())return job.fail(L"Encoding failed.");
    return true;
}

// ---------------------------------------------------------------- export

inline int64_t fileSize(const std::wstring& p) { InFile f; return f.open(p) ? f.size : -1; }

// can the marked part simply be copied? Only if every player shows it right and nothing has to be hidden at its start
inline bool copyFits(const ClipRef& c, int64_t limit) {
    const Movie& m = *c.m;
    const Track& v = m.vt();
    int first = v.firstShown + c.first, sounds = 0;
    if (v.codec != fcc("avc1") || v.extra.size() < 4 || v.extra[1] > 100 || turnsOf(v) || (int)v.order[first] != keyFor(v, first)) return false;
    for (auto& t : m.tracks) {
        if (t.type != 'a') continue;
        if (++sounds > 1 || t.codec != fcc("mp4a") || t.objectType != 0x40) return false;
    }
    if (m.ftyp.size() >= 12 && rd32(&m.ftyp[8]) == fcc("qt  ")) return false;
    int64_t n = 0;
    for (int i = c.first; i <= c.last; i++) n += m.frame(i).size;
    return n < limit;
}

// wraps a finished encoding again: index first, color tagged, times exact
inline int64_t rewrap(const std::wstring& raw, const std::wstring& out, const Color& color, Job& job) {
    Movie m;
    if (!openMovie(m, raw)) { job.fail(L"Encoding failed."); return -1; }
    Track& v = m.tracks[m.video];
    int64_t first = m.frame(0).pts;         // Windows starts the picture a frame or two late
    for (auto& s : v.samples) { s.pts -= first; s.dts -= first; }
    findFrameStops(m);
    tagColor(v, color);
    return exportCut({ { &m, 0, m.frames() - 1 } }, out, job) ? fileSize(out) : -1;
}

// changes the plan for another pass, after this one gave a file of this size
inline void correctPlan(Plan& p, int64_t size, int64_t limit, bool firstPass) {
    double other = p.soundRate / 8. * p.sec + p.fps * p.sec * 16;       // all that is not picture
    double was = std::max(1., size - other), may = std::max(1., limit * .975 - other), asked = p.rate * p.sec / 8;
    if (size > limit && was > asked * 1.35) {
        // grainy pictures hit the encoder's coarsest setting and stay big whatever rate it is given: make them smaller instead
        double k = clamp(sqrt(may / was), .5, .93);
        p.w = even(p.w * k);
        p.h = even(p.h * k);
        p.rate = std::min(p.cap, (int64_t)(may * 8 / p.sec * .95));
        return;
    }
    double safety = size > limit && !firstPass ? .97 : 1;
    p.rate = std::min(p.cap, (int64_t)(p.rate * clamp(may / was, .2, 2.5) * safety));
}

// limit 0: no limit, one good pass
inline bool exportFit(const Clips& clips, const std::wstring& out, int64_t limit, Job& job, FitResult& result, bool allowCopy = true) {
    wchar_t dir[MAX_PATH + 1], name[MAX_PATH];
    GetTempPathW(MAX_PATH, dir);
    if (!GetTempFileNameW(dir, L"ggc", 0, name)) return job.fail(L"Can't write to the temp folder.");
    struct TempFile {
        std::wstring path;
        ~TempFile() { DeleteFileW(path.c_str()); }
    } raw{ name }, best{ raw.path + L"b" }, candidate{ raw.path + L"c" };
    int64_t bestSize = -1;

    if (allowCopy && limit && clips.size() == 1 && copyFits(clips[0], limit) && exportCut(clips, candidate.path, job)) {
        int64_t size = fileSize(candidate.path);
        if (size > 0 && size <= limit) { std::swap(best.path, candidate.path); bestSize = size; result.copied = true; }
    }
    if (bestSize < 0 && !job.cancel) {
        Plan p = planFit(clips, limit);
        if (!limit) limit = INT64_MAX;
        if (p.rate < p.cap && p.rate > 90000) p.rate = (int64_t)(p.rate * .91);     // the encoder tends to overshoot
        result.plan = p;
        if (p.rate < 80000) {
            wchar_t b[96];
            double most = floor(limit * 8 / 200e3);         // seconds
            swprintf(b, 96, L"Too long for %g MB. Mark %.0f %ls or less.", limit / 1e6, most < 120 ? most : floor(most / 60), most < 120 ? L"seconds" : L"minutes");
            return job.fail(b);
        }
        for (int pass = 0; pass < 7; pass++) {
            Color color;
            job.pass = pass + 1;
            job.permille = 0;
            job.err.clear();
            result.soundMissing = false;
            DeleteFileW(candidate.path.c_str());
            if (!encodeRun(clips, p, raw.path, color, result.soundMissing, job)) break;
            int64_t size = rewrap(raw.path, candidate.path, color, job);
            if (size < 0) break;
            result.passes = pass + 1;
            char b[96];
            snprintf(b, 96, " %dx%d@%lldk->%lld", p.w, p.h, (long long)p.rate / 1000, (long long)size);
            result.log += b;

            double grew = bestSize > 0 ? (double)size / bestSize : 9;
            if (size <= limit && size > bestSize) { std::swap(best.path, candidate.path); bestSize = size; result.plan = p; }
            // done when it is close, when more bits gain nothing, or when asking for more no longer makes it bigger
            if (size <= limit && (size >= limit * .95 || p.rate >= p.cap || grew < 1.03 || (pass >= 2 && size >= limit * .9) || pass >= 4)) break;
            correctPlan(p, size, limit, pass == 0);
        }
    }
    if (job.cancel) return job.fail(L"Canceled.");
    if (bestSize < 0) return job.err.empty() ? job.fail(L"Can't get it small enough. Mark a shorter part.") : false;
    job.err.clear();
    result.size = bestSize;
    return MoveFileExW(best.path.c_str(), out.c_str(), MOVEFILE_COPY_ALLOWED) || job.fail(L"Can't write to this folder.");
}
