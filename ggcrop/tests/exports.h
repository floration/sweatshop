// Cuts, joins and encodes videos whose frames carry their number, and reads the numbers back out of the result.
#pragma once
#include "tools.h"

static const wchar_t* const kClip = L"test_results\\clip.mp4", * const kFrag = L"test_results\\frag.mp4", * const kMkv = L"test_results\\clip.mkv";
static const wchar_t* const kFast = L"test_results\\fast.mp4", * const kSmall = L"test_results\\small.mp4", * const kTall = L"test_results\\tall.mp4", * const kMute = L"test_results\\mute.mp4";

// ---------------------------------------------------------------- pixels

// the resize and color code against the same thing written plainly
static void pixelTest() {
    say("pixels");
    const int sw = 321, sh = 241, pitch = 384;
    Bytes data((size_t)pitch * (sh + (sh + 1) / 2) + 64);
    uint32_t seed = 1;
    for (int y = 0; y < sh + (sh + 1) / 2; y++) for (int x = 0; x < pitch; x++) {
        seed = seed * 1664525 + 1013904223;
        data[(size_t)y * pitch + x] = (uint8_t)clamp(128 + (int)(100 * sin(x * .07 + y * .03)) + (int)(seed >> 27) - 16, 0, 255);
    }
    Yuv f;
    f.y = data.data();
    f.uv = f.y + pitch * sh;
    f.pitch = pitch;
    f.w = sw;
    f.h = sh;
    auto sampled = [&](const uint8_t* p, int w, int h, int channels, int c, double x, double y, double rx, double ry) {
        double reachX = std::max(1., rx), reachY = std::max(1., ry), sum = 0, weights = 0;
        for (int j = std::max(0, (int)ceil(y - reachY)); j < h && j <= y + reachY; j++) for (int i = std::max(0, (int)ceil(x - reachX)); i < w && i <= x + reachX; i++) {
            double k = (1 - fabs(i - x) / reachX) * (1 - fabs(j - y) / reachY);
            sum += k * p[(size_t)j * pitch + i * channels + c];
            weights += k;
        }
        return sum / weights;
    };
    int sizes[][2] = { { 321, 241 }, { 160, 120 }, { 77, 90 }, { 500, 400 }, { 642, 99 } };
    for (auto& z : sizes) for (int turns = 0; turns < 4; turns++) {
        int w = z[0], h = z[1], outW = turns & 1 ? h : w, outH = turns & 1 ? w : h;
        std::vector<uint32_t> px((size_t)w * h);
        FrameScaler scaler;
        scaler.toRgb(f, ToRgb(.299, .114, false), outW, outH, turns, px.data());
        double worst = 0;
        for (int y = 0; y < h; y++) for (int x = 0; x < w; x++) {
            auto at = [&](const uint8_t* p, int pw, int ph, int channels, int c) { return sampled(p, pw, ph, channels, c, (x + .5) * pw / w - .5, (y + .5) * ph / h - .5, (double)pw / w, (double)ph / h); };
            double l = (at(f.y, sw, sh, 1, 0) - 16) * 255 / 219, u = (at(f.uv, (sw + 1) / 2, (sh + 1) / 2, 2, 0) - 128) * 255 / 224, v = (at(f.uv, (sw + 1) / 2, (sh + 1) / 2, 2, 1) - 128) * 255 / 224;
            double rgb[] = { l + 1.402 * v, l - .344136 * u - .714136 * v, l + 1.772 * u };
            int tx = turns == 0 ? x : turns == 1 ? h - 1 - y : turns == 2 ? w - 1 - x : y, ty = turns == 0 ? y : turns == 1 ? x : turns == 2 ? h - 1 - y : w - 1 - x;
            uint32_t got = px[(size_t)ty * outW + tx];
            for (int c = 0; c < 3; c++) worst = std::max(worst, fabs(clamp(rgb[c], 0., 255.) - (got >> (16 - c * 8) & 255)));
        }
        check(worst < 5, "%dx%d to %dx%d, turned %d: off by %.1f of 255 at most", sw, sh, w, h, turns, worst);
    }
}

// ---------------------------------------------------------------- plain cuts

#ifndef _WIN32
static const bool kGpus[] = { false };
static void windowsView(const wchar_t*, int, int) {}
#else
static const bool kGpus[] = { false, true };
// what Windows' own mp4 reader makes of the file. It ignores edit lists, so this only informs
static void windowsView(const wchar_t* path, int first, int n) {
    const DWORD video = (DWORD)MF_SOURCE_READER_FIRST_VIDEO_STREAM;
    Ref<IMFSourceReader> r;
    if (FAILED(MFCreateSourceReaderFromURL(path, 0, r.out()))) { check(false, "Windows opens it"); return; }
    r->SetCurrentMediaType(video, 0, mediaType(MFMediaType_Video, MFVideoFormat_NV12).p);
    int count = 0, number = -1;
    double start = 0;
    for (;;) {
        DWORD flags;
        LONGLONG time;
        Ref<IMFSample> s;
        if (FAILED(r->ReadSample(video, 0, 0, &flags, &time, s.out())) || flags & MF_SOURCE_READERF_ENDOFSTREAM) break;
        if (!s || count++) continue;
        Ref<IMFMediaType> type;
        FrameReader reader;
        Picture p;
        r->GetCurrentMediaType(video, type.out());
        if (reader.toScreen(s.p, type.p, 320, 180, 0, p)) number = readNumber(p);
        start = time * 1e-7;
    }
    say("  info    Windows' own reader: %d frames, first is number %d at %.3f s (cut: %d frames from %d)", count, number, start, n, first);
}
#endif
static bool sameBytes(const Movie& source, const Movie& cut, int first) {
    const Track& x = source.vt(), & y = cut.vt();
    int key = keyFor(x, x.firstShown + first);
    for (size_t i = 0; i < y.samples.size(); i++) {
        const Sample& p = x.samples[key + i], & q = y.samples[i];
        Bytes a(p.size), b(q.size);
        if (!source.file.read(p.off, a.data(), p.size) || !cut.file.read(q.off, b.data(), q.size) || a != b) return false;
    }
    return true;
}
static void cutTest(const wchar_t* src, bool numbered) {
    say("%ls", src);
    Movie m;
    if (!openMovie(m, src)) { check(false, "opens: %ls", m.err.c_str()); return; }
    const int N = m.frames();
    say("  info  %d frames, %.3f s, %d key frames, %d tracks, first at %.4f s", N, m.timeOf(N), (int)m.keys.size(), (int)m.tracks.size(), m.timeOf(0));
    if (numbered) {
        int late = 0, wrong = 0;
        auto all = numbers(m);
        for (int i = 0; i < N; i++) {
            late += fabs(m.timeOf(i) - m.timeOf(0) - i * kFrame) > .0006;
            wrong += all[i] != i;
        }
        check(N == kFrames && !late && !wrong, "%d frames, %d at a wrong time, %d with a wrong number", N, late, wrong);
    }
    const wchar_t* out = L"test_results\\cut.mp4";
    int cuts[][2] = { { 0, N - 1 }, { N / 4 + 3, N / 2 + 7 }, { N * 3 / 5, N * 3 / 5 }, { N / 3, N - 1 }, { 0, N / 7 }, { N / 2 + 1, N / 2 + 2 }, { N - 1, N - 1 } };
    for (auto& c : cuts) {
        int first = c[0], last = c[1], n = last - first + 1;
        std::wstring err;
        Movie k;
        if (!cut(m, first, last, out, &err)) { check(false, "export %d-%d: %ls", first, last, err.c_str()); continue; }
        if (!openMovie(k, out)) { check(false, "reopen %d-%d: %ls", first, last, k.err.c_str()); continue; }
        double want = m.timeOf(last + 1) - m.timeOf(first), got = k.timeOf(k.frames());
        check(k.frames() == n && fabs(want - got) < .0011 && fabs(k.timeOf(0)) < .0011, "cut %d-%d: %d frames, %.4f s (want %d, %.4f)", first, last, k.frames(), got, n, want);
        check(sameBytes(m, k, first), "  picture data is byte for byte the source");
        if (k.sound >= 0) {
            const Track& a = k.tracks[k.sound];
            say("  info    sound until %.4f s of %.4f", a.sec(std::min(a.endPts, a.samples.back().pts + a.samples.back().dur)), got);
        }
        if (!numbered) continue;
        for (bool gpu : kGpus) {
            auto v = numbers(k, gpu);
            int wrong = 0;
            for (int i = 0; i < (int)v.size(); i++) wrong += v[i] != first + i;
            check(!wrong, "  shows frames %d to %d (%s, %d wrong)", v[0], v.back(), gpu ? "gpu" : "cpu", wrong);
        }
        auto b = compareBeeps(beeps(k), beepsIn(m, m.timeOf(first), 1e9));
        check(b.worst < .004, "  sound in place (%d beeps, worst %.1f ms)", b.found, b.worst * 1000);
        windowsView(out, first, n);
    }
    DeleteFileW(out);
}

// ---------------------------------------------------------------- encoding to a size

// average picture difference between the source and an encoded cut, in dB (40 = hard to see, 30 = visible)
static double likeness(const Movie& a, int first, int step, const Movie& b) {
    VideoDecoder x(a), y(b);
    if (!x.open(false) || !y.open(false)) return 0;
    x.seekFrame(first);
    Size size = shownSize(b.vt());
    int w = (int)size.w, h = (int)size.h, n = 0;
    double sum = 0;
    auto goTo = [&](VideoDecoder& d, int frame, Picture& p) {
        Decoded s;
        int place = -1;
        for (;;) {
            auto r = d.step(s, place);
            if (r == VideoDecoder::Frame && place >= d.t.firstShown + frame) return d.toScreen(s, w, h, p);
            if (r == VideoDecoder::End || r == VideoDecoder::Broken) return false;
        }
    };
    Picture p, q;
    for (int i = 0; i < b.frames(); i += 5) {
        if (!goTo(x, first + i * step, p) || !goTo(y, i, q)) break;
        double e = 0;
        for (size_t j = 0; j < p.px.size(); j++) for (int c = 0; c < 24; c += 8) {
            int d = (int)(p.px[j] >> c & 255) - (int)(q.px[j] >> c & 255);
            e += d * d;
        }
        e /= p.px.size() * 3;
        sum += e > 1e-3 ? 10 * log10(65025 / e) : 78;
        n++;
    }
    return n ? sum / n : 0;
}

struct Fit {
    const wchar_t* src;
    int first, last;                // last -1: the end
    int64_t limit;
    bool numbered, mayCopy;
    bool sideways = false;          // pretend it was filmed upright
    const wchar_t* keep = 0;        // leave the result there
};
static void fitTest(const Fit& t) {
    Movie m, k;
    if (!openMovie(m, t.src)) { check(false, "opens %ls", t.src); return; }
    int first = t.first, last = t.last < 0 ? m.frames() - 1 : t.last;
    if (t.sideways) {
        Out o;
        for (uint32_t v : { 0u, 0x10000u, 0u, 0xffff0000u, 0u, 0u, 0u, 0u, 0x40000000u }) o.u32(v);
        memcpy(m.tracks[m.video].matrix, o.b.data(), 36);
    }
    const wchar_t* out = t.keep ? t.keep : L"test_results\\fit.mp4";
    DeleteFileW(out);
    Job job;
    FitResult r;
    double start = msNow();
    bool ok = exportFit({ { &m, first, last } }, out, t.limit, job, r, t.mayCopy);
    double took = (msNow() - start) / 1000;
    say("  passes %s", r.log.c_str());
    if (!ok || !openMovie(k, out)) { check(false, "%ls %d-%d under %lld: %ls", t.src, first, last, t.limit, job.err.c_str()); return; }

    int64_t size = fileSize(out);
    check(size > 0 && size <= t.limit && size == r.size, "%ls %d-%d: %lld of %lld bytes (%.1f%%), %d pass(es), %.1f s, %s", t.src, first, last, size, t.limit, size * 100. / t.limit, r.passes, took, r.copied ? "copied" : "encoded");
    int step = r.copied ? 1 : r.plan.steps[0], n = (last - first) / step + 1;
    double want = m.timeOf(last + 1) - m.timeOf(first), got = k.timeOf(k.frames());
    Size s = shownSize(k.vt());
    say("  info    %.0fx%.0f, %.1f fps, picture %lld kbit/s (cap %lld), sound %d kbit/s, likeness %.1f dB", s.w, s.h, k.frames() / got, r.plan.rate / 1000, r.plan.cap / 1000, r.plan.soundRate / 1000, likeness(m, first, step, k));
    check(k.frames() == n && fabs(got - want) < .002 && fabs(k.timeOf(0)) < .002, "  %d frames of %d, %.3f s of %.3f", k.frames(), n, got, want);
    if (m.sound >= 0) check(k.sound >= 0, "  has sound");
    if (t.numbered) {
        auto v = numbers(k);
        int wrong = 0;
        for (int i = 0; i < (int)v.size(); i++) wrong += v[i] != ((first + i * step) & 255);
        check(!wrong, "  starts on %d, ends on %d, %d wrong", v[0], v.back(), wrong);
        auto b = compareBeeps(beeps(k), beepsIn(m, m.timeOf(first), 1e9));
        check(b.worst < .005 && (b.found || want < .7), "  sound in place (%d beeps, worst %.1f ms)", b.found, b.worst * 1000);
    }
    if (!t.keep) DeleteFileW(out);
}
static void fitTests() {
    say("export to a size");
    fitTest({ kClip, 53, 170, 300000, true, false });
    fitTest({ kClip, 0, -1, 170000, true, false });
    fitTest({ kMkv, 70, 130, kDiscordLimit, true, true, false, L"test_results\\fit_web.mp4" });
    fitTest({ kClip, 60, 130, kDiscordLimit, true, true });
    fitTest({ kClip, 20, 90, 400000, false, false, true });
    const wchar_t* game = L"..\\murk\\test_results\\murk_gameplay.mp4", * vhs = L"..\\logo\\intro\\ggsoft-vhs.mp4";
    if (exists(game)) fitTest({ game, 33, -1, 2000000, false, false });
    if (exists(vhs)) fitTest({ vhs, 10, 400, 1500000, false, false });

    const wchar_t* never = L"test_results\\no.mp4";
    Movie m;
    openMovie(m, kClip);
    DeleteFileW(never);
    Job tooSmall, canceled;
    FitResult r;
    bool made = exportFit({ { &m, 0, 199 } }, never, 100000, tooSmall, r, false);
    check(!made && !exists(never), "refuses the impossible: %ls", tooSmall.err.c_str());
    canceled.cancel = true;
    made = exportFit({ { &m, 0, 199 } }, never, 300000, canceled, r, false);
    check(!made && !exists(never), "cancels: %ls", canceled.err.c_str());

    const wchar_t* big = L"test_results\\big.mp4";
    ClipKind heavy;
    heavy.frames = 900;
    heavy.w = 1920;
    heavy.h = 1080;
    heavy.rate = 24000000;
    heavy.grain = true;
    check(makeClip(big, heavy), "made a heavy clip");
    fitTest({ big, 7, -1, kDiscordLimit, true, true });
    fitTest({ big, 7, 400, kDiscordLimit, true, true });
    DeleteFileW(big);
}

// ---------------------------------------------------------------- several clips in one file

struct Piece { const wchar_t* src; int first, last; };

struct Pieces {
    std::vector<std::unique_ptr<Movie>> movies;
    Clips clips;
    std::string name;
    double sec = 0;
    int frames = 0;

    // own: use this movie for all of them
    Pieces(const std::vector<Piece>& list, Movie* own = 0) {
        for (auto& p : list) {
            std::unique_ptr<Movie> m(new Movie);
            if (!own && !openMovie(*m, p.src)) check(false, "opens %ls", p.src);
            clips.push_back({ own ? own : m.get(), p.first, p.last });
            movies.push_back(std::move(m));
            name += " " + std::to_string(p.first) + "-" + std::to_string(p.last);
            sec += clips.back().sec();
            frames += clips.back().frames();
        }
    }
};
static std::vector<double> beepsOf(const ClipRef& c) { double start = c.m->timeOf(c.first); return beepsIn(*c.m, start, start + c.sec()); }

// without encoding: every part shows its own frames with its own sound
static void joinTest(const std::vector<Piece>& list, const wchar_t* keep = 0, Movie* own = 0) {
    Pieces p(list, own);
    say("join%s", p.name.c_str());
    const wchar_t* out = keep ? keep : L"test_results\\join.mp4";
    DeleteFileW(out);
    std::wstring why;
    Job job;
    Movie k;
    if (!check(canJoin(p.clips, why), "can be joined %ls", why.c_str())) return;
    if (!exportCut(p.clips, out, job) || !openMovie(k, out)) { check(false, "joins: %ls%ls", job.err.c_str(), k.err.c_str()); return; }
    if (!check(k.parts.size() == p.clips.size(), "comes apart into %d clips again", (int)k.parts.size())) return;
    auto all = numbers(k);
    for (size_t i = 0; i < p.clips.size(); i++) {
        const ClipRef& c = p.clips[i];
        ClipRef part = { &k, k.parts[i].first, k.parts[i].last };
        int wrong = 0, need = 0;
        for (int j = 0; j < c.frames(); j++) wrong += j >= part.frames() || all[part.first + j] != c.first + j;
        double start = k.timeOf(part.first), sec = part.sec();
        auto source = beepsOf(c);
        auto b = compareBeeps(beepsIn(k, start, start + sec), source);
        for (double t : source) need += t > .025 && t < sec - .025;
        check(part.frames() == c.frames() && fabs(sec - c.sec()) < .0011, "  part %d: %d frames, %.4f s of %.4f", (int)i, part.frames(), sec, c.sec());
        check(!wrong && b.found >= need && b.worst < .004, "    shows its frames (%d wrong), %d of %d beeps in place, worst %.1f ms", wrong, b.found, need, b.worst * 1000);
    }
    if (!keep) DeleteFileW(out);
}
// encoded: the numbers are read from the middle of the canvas each clip was fitted into
static void mixTest(const std::vector<Piece>& list, int64_t limit, const char* what) {
    Pieces p(list);
    std::wstring why;
    bool can = canJoin(p.clips, why);
    say("mix: %s (%ls)", what, can ? L"could be joined" : why.c_str());
    if (!limit) check(!can, "is seen as different");
    const wchar_t* out = L"test_results\\mix.mp4";
    DeleteFileW(out);
    Job job;
    FitResult r;
    Movie k;
    if (!exportFit(p.clips, out, limit, job, r) || !openMovie(k, out)) { check(false, "encodes: %ls", job.err.c_str()); return; }
    Size size = shownSize(k.vt());
    double got = k.timeOf(k.frames());
    check(fabs(got - p.sec) < .004 && k.frames() == p.frames && (!limit || fileSize(out) <= limit), "  %.0fx%.0f, %d frames of %d, %.3f s of %.3f, %lld bytes, passes%s", size.w, size.h, k.frames(), p.frames, got, p.sec, fileSize(out), r.log.c_str());

    int wrong = 0, seen = 0;
    Picture canvas, inner;
    eachPicture(k, false, [&](const Decoded& s, int f, VideoDecoder& d) {
        size_t i = 0;
        while (i < p.clips.size() && f >= p.clips[i].frames()) f -= p.clips[i++].frames();
        if (f < 0 || i == p.clips.size()) return;
        d.toScreen(s, (int)size.w, (int)size.h, canvas);
        Size c = shownSize(p.clips[i].m->vt());
        double z = std::min(size.w / c.w, size.h / c.h);
        inner.w = (int)(c.w * z + .5);
        inner.h = (int)(c.h * z + .5);
        inner.px.clear();
        for (int y = 0; y < inner.h; y++) {
            auto row = canvas.px.begin() + (size_t)(y + (canvas.h - inner.h) / 2) * canvas.w + (canvas.w - inner.w) / 2;
            inner.px.insert(inner.px.end(), row, row + inner.w);
        }
        wrong += readNumber(inner) != p.clips[i].first + f;
        seen++;
        if (i == 1 && f == 5) savePng(limit ? L"test_results\\mix_limit.png" : L"test_results\\mix.png", canvas.px.data(), canvas.w, canvas.h);
    });
    check(!wrong && seen == p.frames, "  every clip shows its own frames (%d wrong of %d)", wrong, seen);
    double start = 0;
    for (size_t i = 0; i < p.clips.size(); i++) {
        double sec = p.clips[i].sec();
        auto source = beepsOf(p.clips[i]), mine = beepsIn(k, start, start + sec);
        auto b = compareBeeps(mine, source);
        // beeps are found to a millisecond, so the first one of the next part may seem to be the last of this one
        bool all = source.empty() ? mine.empty() || mine[0] > sec - .0015 : b.found > 0 || sec < .7;
        if (source.empty() && all) b = BeepCheck();
        if (source.empty() && !mine.empty()) say("  info    heard at %.4f s of %.4f", mine[0], sec);
        check(b.worst < .005 && all, "  part %d sound (%d beeps, worst %.1f ms)", (int)i, b.found, b.worst * 1000);
        start += sec;
    }
    DeleteFileW(out);
}

// the clip without its sound track
static void makeMute() {
    Movie m;
    if (!openMovie(m, kClip)) return;
    m.tracks.erase(m.tracks.begin() + m.sound);
    m.video = 0;
    m.sound = -1;
    cut(m, 0, m.frames() - 1, kMute);
}
// the clip with its sound unpacked to raw samples, the way cameras store it
static bool openRawSound(Movie& m, const wchar_t* file) {
    if (!openMovie(m, kClip)) return false;
    int n = (int)(m.timeOf(m.frames()) * 48000);
    std::vector<float> f((size_t)n * 2);
    {
        AudioDecoder d(m);
        if (!d.open()) return false;
        d.seek(0);
        d.read(0, n, f.data());
    }
    Bytes all((size_t)m.file.size);
    m.file.read(0, all.data(), all.size());
    int64_t base = (int64_t)all.size();
    for (float v : f) {
        int s = (int)(clamp(v, -1.f, 1.f) * 32767);
        all.push_back((uint8_t)s);
        all.push_back((uint8_t)(s >> 8));
    }
    saveFile(file, all.data(), all.size());
    if (!m.file.open(file)) return false;

    Track& t = m.tracks[m.sound];
    t.timescale = t.rate = 48000;
    t.codec = fcc("sowt");
    t.channels = 2;
    t.bits = 16;
    t.littleEndian = true;
    t.bytesPerPacket = t.unitSize = 4;
    t.unitsPerPacket = 1;
    t.extra.clear();
    t.endPts = INT64_MAX;
    t.samples.clear();
    for (int i = 0; i < n; i += 4096) {
        uint32_t u = std::min(4096, n - i);
        t.samples.push_back({ base + i * 4ll, i, i, u * 4, u, u, 1, true });
    }
    Out o;
    o.fullBox("stsd", 0, [&] {
        o.u32(1);
        o.box("sowt", [&] {
            o.zero(6);
            o.u16(1);
            o.zero(8);
            o.u16(2);
            o.u16(16);
            o.zero(4);
            o.u32(48000u << 16);
        });
    });
    t.stsd = o.b;
    return true;
}
static void joinTests() {
    ClipKind fast, small, tall;
    fast.frames = 120;
    fast.rate = 6000000;
    small.frames = tall.frames = 90;
    small.w = 480;
    tall.w = 360;
    tall.h = 640;
    check(makeClip(kFast, fast) && makeClip(kSmall, small) && makeClip(kTall, tall), "made clips of other kinds");
    makeMute();

    joinTest({ { kClip, 53, 107 }, { kClip, 10, 30 }, { kClip, 150, 199 } });
    joinTest({ { kClip, 119, 150 }, { kFrag, 0, 60 }, { kClip, 61, 61 }, { kClip, 0, 199 } });
    joinTest({ { kMkv, 70, 100 }, { kMkv, 20, 45 } });
    joinTest({ { kClip, 53, 107 }, { kFast, 31, 75 }, { kClip, 125, 140 } }, L"test_results\\joined.mp4");
    {
        const wchar_t* file = L"test_results\\raw.bin";
        Movie m;
        if (check(openRawSound(m, file), "made one with raw sound")) joinTest({ { kClip, 53, 107 }, { kClip, 10, 70 }, { kClip, 150, 199 } }, 0, &m);
        m.file.close();
        DeleteFileW(file);
    }
    mixTest({ { kClip, 53, 130 }, { kSmall, 5, 60 }, { kTall, 20, 50 }, { kMute, 100, 140 }, { kClip, 0, 30 } }, 0, "sizes, one without sound");
    mixTest({ { kClip, 53, 130 }, { kMute, 3, 60 } }, 0, "sound missing in one");
    mixTest({ { kClip, 53, 130 }, { kTall, 5, 60 }, { kClip, 0, 60 } }, 500000, "to a size");
    mixTest({ { kClip, 53, 130 }, { kClip, 5, 60 } }, kDiscordLimit, "to a size, same clip twice");
    DeleteFileW(kFast);
    DeleteFileW(kMute);
}

// ---------------------------------------------------------------- a second opinion

// A page that lets a browser say which frames it shows of a few results. tools\browser_check.ps1 opens it in Edge
static const char kPage[] = R"js(<body><script>
const lines = [];
const wait = ms => new Promise(r => setTimeout(r, ms));
const number = v => {
  const c = document.createElement('canvas');
  c.width = 640;
  c.height = 360;
  const g = c.getContext('2d');
  g.drawImage(v, 0, 0, 640, 360);
  let n = 0;
  for (let i = 0; i < 8; i++) if (g.getImageData(i * 80 + 40, 40, 1, 1).data[1] > 125) n |= 1 << i;
  return n;
};
const seek = (v, t) => new Promise(r => { v.onseeked = () => setTimeout(r, 200); v.currentTime = t; });

async function playJoined(v, data) {
  await seek(v, 0);
  const seen = [];
  const next = (now, d) => { seen.push([d.mediaTime, number(v)]); v.requestVideoFrameCallback(next); };
  v.requestVideoFrameCallback(next);
  v.playbackRate = .5;
  await v.play();
  await new Promise(r => { v.onended = r; setTimeout(r, 15000); });
  const frame = t => Math.round(t * 30000 / 1001);
  const want = t => { const f = frame(t); return f < 55 ? 53 + f : f < 100 ? f - 55 + 31 : f - 100 + 125; };
  const wrong = seen.filter(x => x[1] != want(x[0]));
  const missing = [...Array(116).keys()].filter(i => !seen.some(x => frame(x[0]) == i));

  const audio = await new OfflineAudioContext(1, 48000, 48000).decodeAudioData(await (await fetch(data)).arrayBuffer());
  const pcm = audio.getChannelData(0), beeps = [];
  let quiet = 1e9;
  for (let i = 0; i < pcm.length; i++) if (Math.abs(pcm[i]) > .3) { if (quiet > 4800) beeps.push((i / 48000).toFixed(3)); quiet = 0; } else quiet++;
  return `, played ${seen.length} pictures, ${wrong.length} wrong ${wrong.slice(0, 12).map(x => x[0].toFixed(3) + '=' + x[1]).join(' ')}, missing ${missing.join(' ')}, ` +
    `beeps ${beeps.join(' ')} (want 0.200 0.868 1.535 2.103 2.770 3.804, up to 0.021 early after a join)`;
}
async function look(name, base64) {
  const v = document.createElement('video'), data = 'data:video/mp4;base64,' + base64;
  v.muted = true;
  v.preload = 'auto';
  document.body.append(v);
  await new Promise((r, e) => { v.onloadeddata = r; v.onerror = () => e(v.error.message); v.src = data; });
  const opens = number(v), shown = [];
  for (const t of [0.01, 0.51, v.duration - 0.01]) { await seek(v, t); shown.push(number(v)); }
  const played = name.startsWith('join') ? await playJoined(v, data) : '';
  return `RESULT ${name}: ${v.duration.toFixed(3)} s, opens on ${opens}, at 0.01 s ${shown[0]}, at 0.51 s ${shown[1]}, last ${shown[2]}${played}`;
}
(async () => {
)js";

static std::string base64(const Bytes& d) {
    static const char* kLetters = "ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz0123456789+/";
    std::string r;
    for (size_t i = 0; i < d.size(); i += 3) {
        size_t left = d.size() - i;
        uint32_t v = d[i] << 16 | (left > 1 ? d[i + 1] << 8 : 0) | (left > 2 ? d[i + 2] : 0);
        r += kLetters[v >> 18];
        r += kLetters[v >> 12 & 63];
        r += left > 1 ? kLetters[v >> 6 & 63] : '=';
        r += left > 2 ? kLetters[v & 63] : '=';
    }
    return r;
}
static void webPage() {
    struct { const wchar_t* src; const char* name; int first, last; } looks[] = {       // last -1: the file as it is
        { kClip, "mp4 cut 53-107", 53, 107 },
        { kMkv, "mkv cut 70-130", 70, 130 },
        { kFrag, "fragmented cut 119-150", 119, 150 },
        { L"test_results\\fit_web.mp4", "20 MB export 70-130", 0, -1 },
        { L"test_results\\joined.mp4", "joined 53-107 31-75 125-140", 0, -1 },
    };
    std::string page = kPage;
    for (auto& l : looks) {
        const wchar_t* file = l.src;
        if (l.last >= 0) {
            Movie m;
            file = L"test_results\\web.mp4";
            if (!openMovie(m, l.src) || !cut(m, l.first, l.last, file)) continue;
        }
        InFile f;
        if (!f.open(file)) continue;
        Bytes d((size_t)f.size);
        f.read(0, d.data(), d.size());
        page += "try { lines.push(await look('" + std::string(l.name) + "', '" + base64(d) + "')); } catch (e) { lines.push('RESULT error ' + e); }\n";
    }
    page += "for (const l of lines) console.log(l);\nconsole.log('RESULT done');\n})();\n</script>";
    saveFile(L"test_results\\web.html", page.data(), page.size());
    DeleteFileW(L"test_results\\web.mp4");
}
