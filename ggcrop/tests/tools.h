// What the self test and the benchmark share: a log, test videos whose frames show their own number, and ways to read them.
#pragma once
#include "app.h"
#undef small        // a Windows header makes it "char"

static FILE* logFile;
static int failures;

template <class... T> static void say(const char* f, T... values) {
    fprintf(logFile, f, values...);
    fputc('\n', logFile);
    fflush(logFile);
}
template <class... T> static bool check(bool ok, const char* f, T... values) {
    fputs(ok ? "  ok    " : "  FAIL  ", logFile);
    if (!ok) failures++;
    say(f, values...);
    return ok;
}

static double msNow() {
    LARGE_INTEGER t, f;
    QueryPerformanceCounter(&t);
    QueryPerformanceFrequency(&f);
    return t.QuadPart * 1000.0 / f.QuadPart;
}
static bool exists(const wchar_t* path) { return GetFileAttributesW(path) != INVALID_FILE_ATTRIBUTES; }
static void saveFile(const wchar_t* path, const void* data, size_t n) {
    if (FILE* f = _wfopen(path, L"wb")) { fwrite(data, 1, n, f); fclose(f); }
}

// not compressed, only wrapped
static void savePng(const wchar_t* path, const uint32_t* px, int w, int h) {
    Bytes raw;
    for (int y = 0; y < h; y++) {
        raw.push_back(0);
        for (int x = 0; x < w; x++) for (int shift : { 16, 8, 0 }) raw.push_back((uint8_t)(px[(size_t)y * w + x] >> shift));
    }
    Out z;
    z.u16(0x7801);
    for (size_t i = 0; i < raw.size(); i += 65535) {
        size_t n = std::min<size_t>(65535, raw.size() - i);
        z.u8(i + n == raw.size());
        for (size_t v : { n, n >> 8, ~n, ~n >> 8 }) z.u8((uint32_t)v & 255);
        z.put(&raw[i], n);
    }
    uint32_t a = 1, b = 0;
    for (uint8_t c : raw) { a = (a + c) % 65521; b = (b + a) % 65521; }
    z.u32(b << 16 | a);

    static uint32_t table[256];
    if (!table[1]) for (uint32_t i = 0; i < 256; i++) {
        uint32_t c = i;
        for (int k = 0; k < 8; k++) c = c & 1 ? 0xEDB88320 ^ c >> 1 : c >> 1;
        table[i] = c;
    }
    Out o;
    auto chunk = [&](const char (&type)[5], const Bytes& d) {
        o.u32((uint32_t)d.size());
        size_t start = o.b.size();
        o.type(type);
        o.put(d);
        uint32_t c = ~0u;
        for (size_t i = start; i < o.b.size(); i++) c = table[(c ^ o.b[i]) & 255] ^ c >> 8;
        o.u32(~c);
    };
    Out head;
    head.u32(w);
    head.u32(h);
    head.u16(0x0802);
    head.zero(3);
    o.put("\x89PNG\r\n\x1a\n", 8);
    chunk("IHDR", head.b);
    chunk("IDAT", z.b);
    chunk("IEND", {});
    saveFile(path, o.b.data(), o.b.size());
}

// ---------------------------------------------------------------- making videos

static const double kFrame = 1001 / 30000.;     // 29.97 frames a second
enum { kFrames = 200 };

struct ClipKind { int frames = kFrames, w = 640, h = 360, rate = 1500000; bool grain = false, fragmented = false; };     // grain: moving noise, for heavy files

// writes a clip. send(isVideo, data, bytes, time, duration)
struct ClipWriter {
#ifndef _WIN32
    Encoder e;

    bool open(const wchar_t* path, const ClipKind& k) {
        Plan p;
        p.w = k.w;
        p.h = k.h;
        p.fps = 1 / kFrame;
        p.rate = k.rate;
        p.soundRate = 160000;
        Color c;
        c.matrix = c.primaries = k.h < 720 ? 6 : 1;
        return e.open(path, p, c, 48000);
    }
    bool send(bool isVideo, const void* d, size_t n, int64_t time, int64_t dur) { return e.send(isVideo ? e.video : e.sound, n, time, dur, [&](BYTE* p) { memcpy(p, d, n); return true; }); }
    bool finish() { return e.finish(); }
};
#else
    Ref<IMFSinkWriter> w;
    DWORD video, sound;

    bool open(const wchar_t* path, const ClipKind& k);
    bool send(bool isVideo, const void* d, size_t n, int64_t time, int64_t dur) {
        auto s = makeSample(n, time, dur, [&](BYTE* p) { memcpy(p, d, n); return true; });
        return s && SUCCEEDED(w->WriteSample(isVideo ? video : sound, s.p));
    }
    bool finish() { return SUCCEEDED(w->Finalize()); }
};
inline bool ClipWriter::open(const wchar_t* path, const ClipKind& k) {
    Ref<IMFAttributes> at, settings;
    MFCreateAttributes(at.out(), 2);
    at->SetGUID(MF_TRANSCODE_CONTAINERTYPE, k.fragmented ? MFTranscodeContainerType_FMPEG4 : MFTranscodeContainerType_MPEG4);
    at->SetUINT32(MF_SINK_WRITER_DISABLE_THROTTLING, 1);
    if (FAILED(MFCreateSinkWriterFromURL(path, 0, at.p, w.out()))) return false;

    auto h264 = videoType(MFVideoFormat_H264, k.w, k.h, 30000, 1001, MFVideoInterlace_Progressive);
    auto nv12 = videoType(MFVideoFormat_NV12, k.w, k.h, 30000, 1001, MFVideoInterlace_Progressive);
    auto aac = audioType(MFAudioFormat_AAC, 48000, 2), pcm = audioType(MFAudioFormat_PCM, 48000, 2);
    h264->SetUINT32(MF_MT_AVG_BITRATE, k.rate);
    h264->SetUINT32(MF_MT_MPEG2_PROFILE, 100);
    nv12->SetUINT32(MF_MT_DEFAULT_STRIDE, k.w);
    aac->SetUINT32(MF_MT_AUDIO_AVG_BYTES_PER_SECOND, 20000);
    pcm->SetUINT32(MF_MT_AUDIO_AVG_BYTES_PER_SECOND, 192000);
    pcm->SetUINT32(MF_MT_AUDIO_BLOCK_ALIGNMENT, 4);
    MFCreateAttributes(settings.out(), 2);
    settings->SetUINT32(CODECAPI_AVEncMPVGOPSize, 60);
    settings->SetUINT32(CODECAPI_AVEncMPVDefaultBPictureCount, 2);
    if (FAILED(w->AddStream(h264.p, &video)) || FAILED(w->AddStream(aac.p, &sound))) return false;
    return SUCCEEDED(w->SetInputMediaType(video, nv12.p, settings.p)) && SUCCEEDED(w->SetInputMediaType(sound, pcm.p, 0)) && SUCCEEDED(w->BeginWriting());
}
#endif

// The number of a frame is in its top, as 8 light or dark bars. A key frame every 60, B-frames, a short beep at every 20th frame
static bool makeClip(const wchar_t* path, const ClipKind& k = ClipKind()) {
    ClipWriter w;
    if (!w.open(path, k)) return false;
    Bytes picture((size_t)k.w * k.h * 3 / 2, 128);
    std::vector<int16_t> beep;
    int64_t pos = 0;
    for (int n = 0; n < k.frames; n++) {
        for (int y = 0; y < k.h; y++) for (int x = 0; x < k.w; x++) {
            int v = 60 + ((x + n * 4) / 32 + y / 32 & 1) * 90;
            if (k.grain) v += ((x + n * 7) * 7919u ^ (y + n * 3) * 104729u) * 2654435761u >> 28;
            if (y < k.h * 2 / 9) v = n >> x * 8 / k.w & 1 ? 220 : 30;
            picture[(size_t)y * k.w + x] = (uint8_t)v;
        }
        if (!w.send(true, picture.data(), picture.size(), llround(n * kFrame * 1e7), llround(kFrame * 1e7))) return false;

        int64_t start = pos, end = llround((n + 1) * kFrame * 48000);
        beep.clear();
        for (; pos < end; pos++) {
            double t = pos / 48000., in = fmod(t, 20 * kFrame);
            int16_t v = in < 0.02 ? (int16_t)(20000 * sin(t * 6283.2 * 2)) : 0;
            beep.insert(beep.end(), 2, v);
        }
        if (!w.send(false, beep.data(), beep.size() * 2, start * 10000000 / 48000, (pos - start) * 10000000 / 48000)) return false;
    }
    return w.finish();
}

// a small mkv made from an mp4: millisecond times, simple blocks
static void makeMkv(const Movie& m, const wchar_t* path) {
    auto element = [](Out& d, uint32_t id, const Bytes& b) {
        for (int shift = 24; shift >= 0; shift -= 8) if (id >> shift) d.u8(id >> shift);
        d.u32(0x10000000 | (uint32_t)b.size());
        d.put(b);
    };
    auto number = [&](Out& d, uint32_t id, uint32_t v) { Out x; x.u32(v); element(d, id, x.b); };
    auto text = [&](Out& d, uint32_t id, const char* s) { element(d, id, Bytes(s, s + strlen(s))); };
    auto endless = [](Out& d, uint32_t id) { d.u32(id); d.u8(1); d.u32(~0u); d.u16(0xffff); d.u8(0xff); };      // an element of unknown length

    const Track& v = m.vt(), & a = m.tracks[m.sound];
    Out o, head, tracks, t1, t2, size, sound, rate;
    text(head, 0x4282, "matroska");
    element(o, 0x1A45DFA3, head.b);
    endless(o, 0x18538067);

    number(t1, 0xD7, 1);
    number(t1, 0x83, 1);
    text(t1, 0x86, "V_MPEG4/ISO/AVC");
    element(t1, 0x63A2, v.extra);
    number(t1, 0x23E383, 33366667);
    number(size, 0xB0, v.width);
    number(size, 0xBA, v.height);
    element(t1, 0xE0, size.b);
    element(tracks, 0xAE, t1.b);

    number(t2, 0xD7, 2);
    number(t2, 0x83, 2);
    text(t2, 0x86, "A_AAC");
    element(t2, 0x63A2, a.extra);
    rate.u32(0x473B8000);       // 48000 as a float
    element(sound, 0xB5, rate.b);
    number(sound, 0x9F, 2);
    element(t2, 0xE1, sound.b);
    element(tracks, 0xAE, t2.b);
    element(o, 0x1654AE6B, tracks.b);

    int64_t cluster = -100000;
    for (size_t i = 0, j = 0; i < v.samples.size() || j < a.samples.size();) {
        bool isVideo = j >= a.samples.size() || (i < v.samples.size() && v.sec(v.samples[i].dts) <= a.sec(a.samples[j].dts));
        const Sample& s = isVideo ? v.samples[i++] : a.samples[j++];
        int64_t ms = std::max<int64_t>(0, llround((isVideo ? v : a).sec(s.pts) * 1000));
        if (ms - cluster > 2000 || ms < cluster - 1000) {
            cluster = ms;
            endless(o, 0x1F43B675);
            number(o, 0xE7, (uint32_t)cluster);
        }
        Out b;
        b.u8(isVideo ? 0x81 : 0x82);
        b.u16((uint32_t)(ms - cluster) & 0xffff);
        b.u8(s.key ? 0x80 : 0);
        m.file.read(s.off, b.grow(s.size), s.size);
        element(o, 0xA3, b.b);
    }
    saveFile(path, o.b.data(), o.b.size());
}

static bool cut(const Movie& m, int first, int last, const wchar_t* path, std::wstring* err = 0) {
    Job job;
    DeleteFileW(path);
    bool ok = exportCut({ { &m, first, last } }, path, job);
    if (err) *err = job.err;
    return ok;
}

// ---------------------------------------------------------------- reading them

static int readNumber(const Picture& p) {
    int n = 0;
    for (int i = 0; i < 8; i++) if ((p.px[(size_t)(p.h / 9) * p.w + (i * 2 + 1) * p.w / 16] >> 8 & 255) > 125) n |= 1 << i;
    return n;
}

// decodes from the start, calls f(sample, shown frame, decoder) for every picture
template <class F> static bool eachPicture(const Movie& m, bool gpu, F f) {
    VideoDecoder d(m);
    if (!d.open(gpu)) { say("  (decoder would not open, gpu %d)", gpu); return false; }
    Decoded s;
    int place = 0;
    for (;;) {
        auto r = d.step(s, place);
        if (r == VideoDecoder::End || r == VideoDecoder::Broken) return r == VideoDecoder::End;
        if (r == VideoDecoder::Frame) f(s, place - m.vt().firstShown, d);
    }
}
// the number every shown frame carries, -1 for frames that never came
static std::vector<int> numbers(const Movie& m, bool gpu = false) {
    std::vector<int> r(m.frames(), -1);
    Picture p;
    eachPicture(m, gpu, [&](const Decoded& s, int f, VideoDecoder& d) {
        if (f >= 0 && f < m.frames() && d.toScreen(s, 320, 180, p)) r[f] = readNumber(p);
    });
    return r;
}
static std::vector<double> beeps(const Movie& m) {
    std::vector<double> r;
    if (m.sound < 0) return r;
    AudioDecoder d(m);
    if (!d.open()) { say("  (no audio decoder)"); return r; }
    d.seek(0);
    std::vector<float> f(96);
    double quiet = 1;
    int n = (int)(m.timeOf(m.frames()) * d.rate);
    for (int p = 0; p + 48 < n; p += 48) {
        d.read(p, 48, f.data());
        float loudest = 0;
        for (float v : f) loudest = std::max(loudest, fabsf(v));
        if (loudest <= .3f) { quiet += 48. / d.rate; continue; }
        if (quiet > .1) r.push_back((double)p / d.rate);
        quiet = 0;
    }
    return r;
}
// between two times, counted from the first
static std::vector<double> beepsIn(const Movie& m, double from, double to) {
    std::vector<double> r;
    for (double t : beeps(m)) if (t >= from && t < to) r.push_back(t - from);
    return r;
}

struct BeepCheck { int found = 0; double worst = 0; };      // worst: seconds away from where one belongs
static BeepCheck compareBeeps(const std::vector<double>& got, const std::vector<double>& wanted) {
    BeepCheck r;
    for (double t : got) {
        if (t <= .025) continue;        // one that is cut in half by the start
        double nearest = 9;
        for (double u : wanted) nearest = std::min(nearest, fabs(u - t));
        r.worst = std::max(r.worst, nearest);
        r.found++;
    }
    return r;
}

// ---------------------------------------------------------------- a window nobody sees

static void pump(int ms) {
    MSG m;
    double end = msNow() + ms;
    do {
        while (PeekMessageW(&m, 0, 0, 0, PM_REMOVE)) DispatchMessageW(&m);
        Sleep(1);
    } while (msNow() < end);
}
template <class F> static bool waitFor(F done, int ms) {
    double end = msNow() + ms;
    while (!done() && msNow() < end) pump(0);
    return done();
}
static bool idle(const App& a) { return !a.loading && a.queue.empty() && !a.saving; }
// until everything is loaded and saved and the wanted frame is on the screen
static bool settle(App& a, int ms = 15000) { return waitFor([&] { return idle(a) && a.player && a.player->isShown(a.clip().cur); }, ms); }
static void shot(App& a, const wchar_t* path) { a.render(); savePng(path, a.g.px, a.W, a.H); }
static void press(App& a, WPARAM key) { SendMessageW(a.wnd, WM_KEYDOWN, key, 0); }
static void mouseDown(App& a, int x, int y) { SendMessageW(a.wnd, WM_LBUTTONDOWN, 0, MAKELPARAM(x, y)); }
static void mouseMove(App& a, int x, int y) { SendMessageW(a.wnd, WM_MOUSEMOVE, 0, MAKELPARAM(x, y)); }
static void mouseUp(App& a) { SendMessageW(a.wnd, WM_LBUTTONUP, 0, 0); }
static void click(App& a, const Box4& r) { mouseDown(a, r.midX(), r.midY()); mouseUp(a); }
