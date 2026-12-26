// "bench" in obj\autotest: how long everything takes, and fingerprints of what comes out. Results in test_results\bench.log.
// The sources stay in test_results\ref, so times and fingerprints can be compared from one version to the next.
#pragma once
#include "tools.h"

// best of several runs, in milliseconds
template <class F> static double best(int runs, F work) {
    double b = 1e30;
    while (runs--) { double t = msNow(); work(); b = std::min(b, msNow() - t); }
    return b;
}
static uint64_t fingerprint(const void* data, size_t n) {
    uint64_t h = 14695981039346656037ull;
    for (size_t i = 0; i < n; i++) h = (h ^ ((const uint8_t*)data)[i]) * 1099511628211ull;
    return h;
}
static uint64_t fingerprint(const wchar_t* path) {
    InFile f;
    if (!f.open(path)) return 0;
    Bytes b((size_t)f.size);
    f.read(0, b.data(), b.size());
    return fingerprint(b.data(), b.size());
}
static double cpuMs() {
    FILETIME start, end, k, u;
    GetProcessTimes(GetCurrentProcess(), &start, &end, &k, &u);
    return ((((uint64_t)k.dwHighDateTime + u.dwHighDateTime) << 32) + k.dwLowDateTime + u.dwLowDateTime) / 1e4;
}

struct BenchFiles {
    const wchar_t* clip = L"test_results\\ref\\clip.mp4", * frag = L"test_results\\ref\\frag.mp4", * mkv = L"test_results\\ref\\clip.mkv";
    const wchar_t* big = L"test_results\\ref\\big.mp4", * longMp4 = L"test_results\\ref\\long.mp4", * longMkv = L"test_results\\ref\\long.mkv";
    const wchar_t* out = L"test_results\\bench.mp4";

    void make() const {
        CreateDirectoryW(L"test_results\\ref", 0);
        Movie m, l;
        ClipKind fragmented, heavy;
        fragmented.fragmented = true;
        heavy.frames = 300;
        heavy.w = 1920;
        heavy.h = 1080;
        heavy.rate = 24000000;
        heavy.grain = true;
        if (!exists(clip)) makeClip(clip);
        if (!exists(frag)) makeClip(frag, fragmented);
        if (!exists(big)) makeClip(big, heavy);
        openMovie(m, clip);
        if (!exists(mkv)) makeMkv(m, mkv);
        if (!exists(longMp4)) { Job job; exportCut(Clips(300, { &m, 0, 199 }), longMp4, job); }     // 60000 frames
        openMovie(l, longMp4);
        if (!exists(longMkv)) makeMkv(l, longMkv);
    }
};

static void benchFiles(const BenchFiles& f) {
    say("open");
    for (auto p : { f.clip, f.frag, f.mkv, f.longMp4, f.longMkv }) {
        int n = 0;
        double t = best(5, [&] { Movie m; openMovie(m, p); n = m.frames(); });
        say("  %-34ls %9.2f ms  (%d frames)", p, t, n);
    }
    say("cut, fingerprints of the files");
    for (auto p : { f.clip, f.frag, f.mkv, f.big, f.longMp4, f.longMkv }) {
        Movie m;
        openMovie(m, p);
        int n = m.frames(), cuts[][2] = { { 0, n - 1 }, { n / 4 + 3, n * 3 / 4 }, { n / 2 + 1, n / 2 + 2 } };
        for (auto& c : cuts) {
            double t = best(3, [&] { cut(m, c[0], c[1], f.out); });
            say("  %-34ls %6d-%-6d %9.2f ms  %016llx  %lld bytes", p, c[0], c[1], t, fingerprint(f.out), fileSize(f.out));
        }
    }
    Movie m, k, l;
    Job job;
    std::wstring why;
    openMovie(m, f.clip);
    openMovie(k, f.frag);
    openMovie(l, f.longMp4);
    DeleteFileW(f.out);
    exportCut({ { &m, 53, 107 }, { &k, 10, 40 }, { &m, 150, 199 } }, f.out, job);
    say("  join %016llx", fingerprint(f.out));
    Clips many(40, { &k, 7, 190 });
    many.push_back({ &l, 70, 50000 });
    say("  can these 41 join: %9.3f ms", best(20, [&] { canJoin(many, why); }));
}

static void benchPictures(const BenchFiles& f) {
    say("pictures, 1080p source");
    Movie m;
    openMovie(m, f.big);
    for (bool gpu : { false, true }) {
        VideoDecoder d(m);
        if (!d.open(gpu)) continue;
        Ref<IMFSample> s;
        int place, n = 0;
        double t = msNow();
        for (;;) {
            auto r = d.step(s, place);
            if (r == VideoDecoder::End || r == VideoDecoder::Broken || (r == VideoDecoder::Frame && ++n == 200)) break;
        }
        say("  decode, gpu %d                   %9.3f ms a frame", gpu, (msNow() - t) / n);

        Picture p;
        IMFMediaType* type = d.d.type.p;
        struct { int w, h, turns; } sizes[] = { { 896, 504, 0 }, { 1920, 1080, 0 }, { 2560, 1440, 0 }, { 504, 896, 1 } };
        for (auto& z : sizes) say("  to screen %4dx%-4d, turn %d      %9.3f ms", z.w, z.h, z.turns, best(30, [&] { d.reader.toScreen(s.p, type, z.w, z.h, z.turns, p); }));
        Bytes nv(1920 * 1080 * 3 / 2);
        for (int turn = 0; turn < 4; turn++) {
            int w = turn & 1 ? 720 : 1280, h = turn & 1 ? 1280 : 720;
            say("  to encoder 720p, turn %d         %9.3f ms", turn, best(10, [&] { d.reader.toEncoder(s.p, type, w, h, turn, nv.data()); }));
        }
        say("  to encoder, same size           %9.3f ms", best(30, [&] { d.reader.toEncoder(s.p, type, 1920, 1080, 0, nv.data()); }));
    }
}

static void benchSoundAndEncoder(const BenchFiles& f) {
    Movie l, m;
    openMovie(l, f.longMp4);
    openMovie(m, f.big);
    std::vector<float> pcm(1920 * 2);
    say("sound, one minute                  %9.2f ms", best(3, [&] {
        AudioDecoder d(l);
        d.open();
        d.seek(0);
        for (int i = 0; i < 1500; i++) d.read(i * 1920, 1920, pcm.data());
    }));
    Job job;
    FitResult r;
    DeleteFileW(f.out);
    double cpu = cpuMs(), t = msNow();
    exportFit({ { &m, 0, 299 } }, f.out, 8000000, job, r, false);
    t = msNow() - t;
    say("encode 300 frames of 1080p         %9.0f ms, %.0f ms of cpu, %d passes %s", t, cpuMs() - cpu, r.passes, r.log.c_str());
}

static void benchWindow(const BenchFiles& f) {
    say("window");
    static App a;
    a.mute = true;
    if (!a.create(false)) return;
    for (auto p : { f.clip, f.big, f.longMp4 }) {
        a.clear();
        double t = msNow();
        a.open(p);
        settle(a);
        say("  drop to picture %-28ls %6.0f ms", p, msNow() - t);
        int n = a.clip().movie->frames();
        auto goes = [&](int times, auto where) {
            double start = msNow();
            for (int i = 0; i < times; i++) { a.go(where(i), App::Playhead); settle(a); }
            return (msNow() - start) / times;
        };
        say("    jump                           %9.1f ms", goes(12, [&](int i) { return (i * 7919 + 31) % n; }));
        goes(1, [&](int) { return n / 2; });
        say("    one frame back                 %9.1f ms", goes(40, [&](int i) { return n / 2 - i; }));
        say("    paint                          %9.3f ms", best(50, [&] { a.render(); }));

        goes(1, [](int) { return 0; });
        double cpu = cpuMs();
        t = msNow();
        press(a, VK_SPACE);
        waitFor([&] { return !a.player->playing; }, 4000);
        double took = msNow() - t;
        say("    playing                        %9.1f %% of one core", (cpuMs() - cpu) / took * 100);
        if (a.player->playing) press(a, VK_SPACE);

        pump(300);
        int woken = 0;
        MSG m;
        for (t = msNow(); msNow() - t < 1500;) {
            MsgWaitForMultipleObjects(0, 0, FALSE, 100, QS_ALLINPUT);
            while (PeekMessageW(&m, 0, 0, 0, PM_REMOVE)) { DispatchMessageW(&m); woken++; }
        }
        say("    doing nothing                  %9.1f wakeups a second", woken / 1.5);
    }
    for (int i = 0; i < 9; i++) a.open(f.longMp4);
    settle(a, 60000);
    a.select(4);
    settle(a);
    say("  %d blocks, paint               %9.3f ms", a.count(), best(50, [&] { a.render(); }));
    say("  %d blocks, start moved         %9.3f ms", a.count(), best(20, [&] { a.changed(); }));
    a.clear();
    DestroyWindow(a.wnd);
}

static int bench() {
    logFile = fopen("test_results\\bench.log", "w");
    if (!logFile) return 2;
    BenchFiles f;
    f.make();
    benchFiles(f);
    benchPictures(f);
    benchSoundAndEncoder(f);
    benchWindow(f);
    DeleteFileW(f.out);
    fclose(logFile);
    return 0;
}
