// Turns samples into pictures and sound, with the ffmpeg that is installed. It gets our samples through a pipe and gives
// back raw pictures through another, so it never sees the file itself and which frame is which stays our business.
#pragma once
#include "../movie.h"
#include "../picture.h"
#include "../soundtrack.h"
#include "mkvpipe.h"
#include "process.h"
#include <mutex>

inline std::string ffmpeg() { return findProgram("ffmpeg"); }

static const wchar_t* const kDecoderName = L"ffmpeg";
inline const wchar_t* noPicture() {
    return ffmpeg().empty() ? L"ffmpeg is not installed, so there is no picture. Cutting still works." : L"ffmpeg has no decoder for this video, so no picture. Cutting still works.";
}
inline const wchar_t* cantEncode() { return ffmpeg().empty() ? L"This needs ffmpeg, which is not installed." : 0; }

// the option against doubled and dropped pictures, it was renamed in ffmpeg 5.1
inline std::string everyFrame() {
    static const bool renamed = outputOf({ ffmpeg(), "-hide_banner", "-h", "long" }).find("-fps_mode") != std::string::npos;
    return renamed ? "-fps_mode" : "-vsync";
}

// writes what fits into the pipe, from done on. False = the other side is gone
inline bool pour(int pipe, const Bytes& b, size_t& done) {
    while (done < b.size()) {
        ssize_t k = write(pipe, b.data() + done, b.size() - done);
        if (k < 0 && errno == EINTR) continue;
        if (k < 0) return errno == EAGAIN;
        done += k;
    }
    return true;
}

// ---------------------------------------------------------------- the video track

struct RawFrame {
    std::vector<uint8_t> px;        // NV12
    int w = 0, h = 0, place = 0;
    int matrix = 0, primaries = 0, transfer = 0;        // mp4 numbers, 0 = not said

    int pitch() const { return (w + 1) & ~1; }
    size_t bytes() const { return (size_t)w * h + (size_t)pitch() * ((h + 1) / 2); }
};
typedef std::shared_ptr<RawFrame> Decoded;

struct VideoDecoder {
    enum Step { Broken = -1, Busy, Frame, End };
    enum { kKeepsRange = false };   // ffmpeg brings everything down to 16-235

    const Movie& m;
    const Track& t;
    bool onGpu = false;
    int next = 0;                   // decode index of the next sample to feed
    int from = 0;                   // pictures at places before this are not needed
    int skipped = -1;               // the last place that was left out since the last seek

    VideoDecoder(const Movie& m) : m(m), t(m.vt()), place(t.samples.size()) {
        for (size_t i = 0; i < t.order.size(); i++) place[t.order[i]] = (int)i;
    }

    bool open(bool useGpu) {
        if (useGpu || !codec() || ffmpeg().empty()) return false;
        from = 0;
        seek(0);
        return true;
    }
    bool openAny() { return open(false); }
    // ffmpeg takes a moment to start. Ending it before it gave anything would leave a moving timeline without pictures
    bool starting() const { return ff.pid && ff.err >= 0 && !gave; }

    void seek(int key) { ff.kill(); next = key; skipped = -1; }
    void seekFrame(int f) { from = t.firstShown + f; seek(keyFor(t, from)); }

    // waits a little for something to happen. at: the picture's place in Track::order
    Step step(Decoded& s, int& at) {
        if (!ff.pid && !start()) return Broken;
        pollfd p[3] = { { ff.in, POLLOUT, 0 }, { coming.empty() ? -1 : ff.out, POLLIN, 0 }, { ff.err, POLLIN, 0 } };
        if (ff.in >= 0 || p[1].fd >= 0 || ff.err >= 0) poll(p, 3, 20);
        if (p[2].revents) listen();
        if (p[0].revents && !feed()) return Broken;
        if (p[1].revents && receive()) {
            listen();               // the color comes right behind the line that announced the picture
            s = std::move(coming.front());
            coming.pop_front();
            at = s->place;
            filled = 0;
            gave = worked = true;
            return Frame;
        }
        if (ff.err >= 0 || (!coming.empty() && ff.out >= 0)) return Busy;
        return worked ? End : Broken;
    }

    bool toScreen(const Decoded& s, int w, int h, Picture& pic) {
        double kr = .2126, kb = .0722;                                                      // BT.709
        int matrix = color(s).matrix;
        if (matrix == 6 || matrix == 7) { kr = .299; kb = .114; }
        if (matrix == 9) { kr = .2627; kb = .0593; }                                        // BT.2020
        pic.w = w;
        pic.h = h;
        pic.px.resize((size_t)w * h);
        scaler.toRgb(view(*s), ToRgb(kr, kb, false), w, h, turnsOf(t), pic.px.data());
        return true;
    }
    bool toEncoder(const Decoded& s, int w, int h, uint8_t* out) { scaler.toNv12(view(*s), w, h, turnsOf(t), out); return true; }

    // what ffmpeg says about the color, or what is usual for this size if it says nothing
    Color color(const Decoded& s) const {
        Color c;
        if (s->h < 720) c.primaries = c.matrix = 6;
        if (s->matrix) c.matrix = s->matrix;
        if (s->primaries) c.primaries = s->primaries;
        if (s->transfer) c.transfer = s->transfer;
        return c;
    }

private:
    Process ff;
    MkvPipe mkv;
    FrameScaler scaler;
    std::vector<int> place;             // decode index -> place in Track::order
    size_t written = 0, filled = 0;     // of mkv.o, and of coming.front()
    std::string lines;                  // from ffmpeg, the last one is not complete yet
    std::deque<Decoded> coming;         // pictures that were announced
    std::vector<Decoded> pool;          // for using their memory again
    bool gave = false, worked = false;  // a picture came: since the last seek, ever

    const char* codec() const {
        if (t.isAvc()) return "V_MPEG4/ISO/AVC";
        if (t.isHevc()) return "V_MPEGH/ISO/HEVC";
        if (t.codec == fcc("av01")) return "V_AV1";
        if (t.codec == fcc("vp09")) return "V_VP9";
        if (t.codec == fcc("mp4v")) return "V_MPEG4/ISO/ASP";
        return 0;
    }
    static Yuv view(const RawFrame& f) {
        Yuv v;
        v.w = f.w;
        v.h = f.h;
        v.pitch = f.pitch();
        v.y = f.px.data();
        v.uv = v.y + (size_t)v.pitch * f.h;
        return v;
    }

    // the times are the places in Track::order, so every picture comes back with its own
    bool start() {
        std::string filter = "scale=out_range=tv,format=nv12,showinfo=checksum=0";
        if (from > 0) filter = "select=gte(pts\\," + std::to_string(from) + ")," + filter;
        if (!ff.start({ ffmpeg(), "-hide_banner", "-nostats", "-nostdin", "-threads", "8", "-copyts", "-probesize", "32", "-analyzeduration", "0", "-f", "matroska", "-i", "pipe:0",
            "-map", "0:v", "-vf", filter, everyFrame(), "passthrough", "-f", "rawvideo", "pipe:1" }, Process::In | Process::OutPipe | Process::Err)) return false;
        ff.dontWait();
        MkvPipe::Entry e;
        e.codec = codec();
        e.w = t.width;
        e.h = t.height;
        if (t.codec != fcc("vp09")) e.setup = t.extra;
        mkv.begin(1000000, { e });
        written = filled = 0;
        lines.clear();
        coming.clear();
        gave = false;
        skipped = from - 1;
        return true;
    }
    bool feed() {
        for (;;) {
            if (!pour(ff.in, mkv.o.b, written)) { ff.close(ff.in); return true; }
            if (written < mkv.o.b.size()) return true;
            mkv.o.b.clear();
            written = 0;
            if (next >= (int)t.samples.size()) { ff.close(ff.in); return true; }
            const Sample& s = t.samples[next];
            if (!m.file.read(s.off, mkv.block(1, place[next], 0, s.size, s.key), s.size)) return false;
            next++;
        }
    }

    // "showinfo" announces every picture with a line, and a second one about its color
    void listen() {
        char b[4096];
        while (ff.err >= 0) {
            ssize_t n = read(ff.err, b, sizeof b);
            if (n < 0 && errno == EINTR) continue;
            if (n < 0) break;
            if (!n) { ff.close(ff.err); break; }
            lines.append(b, n);
        }
        size_t at = 0;
        for (size_t end; (end = lines.find('\n', at)) != std::string::npos; at = end + 1) hear(lines.substr(at, end - at));
        lines.erase(0, at);
    }
    void hear(const std::string& line) {
        if (line.find("showinfo") == std::string::npos) return;
        const char* pts = strstr(line.c_str(), " pts:"), * size = strstr(line.c_str(), " s:");
        int w = 0, h = 0;
        if (pts && size && sscanf(size + 3, "%dx%d", &w, &h) == 2 && w > 0 && h > 0) {
            Decoded f = spare();
            *f = { std::move(f->px), w, h, atoi(pts + 5) };
            f->px.resize(f->bytes());
            coming.push_back(f);
            return;
        }
        if (coming.empty()) return;
        auto number = [&](const char* key, std::initializer_list<std::pair<const char*, int>> known) {
            size_t p = line.find(key);
            if (p == std::string::npos) return 0;
            p += strlen(key);
            std::string word = line.substr(p, line.find(' ', p) - p);
            for (auto& k : known) if (word == k.first) return k.second;
            return 0;
        };
        RawFrame& f = *coming.back();
        if (int v = number("color_space:", { { "bt709", 1 }, { "bt470bg", 6 }, { "smpte170m", 6 }, { "fcc", 6 }, { "smpte240m", 7 }, { "bt2020nc", 9 }, { "bt2020c", 9 } })) f.matrix = v;
        if (int v = number("color_primaries:", { { "bt709", 1 }, { "bt470bg", 5 }, { "smpte170m", 6 }, { "smpte240m", 7 }, { "bt2020", 9 }, { "smpte432", 12 } })) f.primaries = v;
        if (int v = number("color_trc:", { { "bt709", 1 }, { "smpte170m", 1 }, { "bt2020-10", 1 }, { "iec61966-2-1", 13 }, { "smpte2084", 16 }, { "arib-std-b67", 18 } })) f.transfer = v;
    }
    Decoded spare() {
        for (auto& f : pool) if (f.use_count() == 1) return f;
        Decoded f = std::make_shared<RawFrame>();
        if (pool.size() < 8) pool.push_back(f);
        return f;
    }

    // true = the first of the coming pictures is complete
    bool receive() {
        RawFrame& f = *coming.front();
        const size_t whole = (size_t)f.w * f.h + (size_t)f.pitch() * ((f.h + 1) / 2);
        while (filled < whole) {
            ssize_t n = read(ff.out, f.px.data() + filled, whole - filled);
            if (n < 0 && errno == EINTR) continue;
            if (n < 0) return false;
            if (!n) { ff.close(ff.out); return false; }
            filled += n;
        }
        if (f.w == f.pitch()) return true;
        // odd width: the rows of brightness get as long as the ones of color
        f.px.resize((size_t)f.pitch() * (f.h + (f.h + 1) / 2));
        memmove(&f.px[(size_t)f.pitch() * f.h], &f.px[(size_t)f.w * f.h], (size_t)f.pitch() * ((f.h + 1) / 2));
        for (int y = f.h - 1; y > 0; y--) memmove(&f.px[(size_t)y * f.pitch()], &f.px[(size_t)y * f.w], f.w);
        return true;
    }
};

// ---------------------------------------------------------------- the sound track

struct AudioDecoder : SoundTrack {
    AudioDecoder(const Movie& m) : SoundTrack(m) {}

    bool open() {
        if (isRaw()) return openRaw();
        bool mp4a = t.codec == fcc("mp4a");
        rate = t.rate ? t.rate : (int)t.timescale;
        in.video = false;
        in.channels = std::max(1, t.channels);
        in.setup.clear();
        if (mp4a && (t.objectType == 0x40 || t.objectType == 0x67) && !t.extra.empty()) { readAacSetup(rate, in.channels); in.codec = "A_AAC"; in.setup = t.extra; }
        else if (t.codec == fcc(".mp3") || (mp4a && (t.objectType == 0x6B || t.objectType == 0x69))) in.codec = "A_MPEG/L3";
        else if (t.codec == fcc("Opus")) { in.codec = "A_OPUS"; in.setup = t.extra; }
        else if (t.codec == fcc("fLaC")) { in.codec = "A_FLAC"; in.setup = t.extra; }
        else if (t.codec == fcc("ac-3")) in.codec = "A_AC3";
        else return false;
        in.rate = rate;
        rate = rate % 11025 ? 48000 : 44100;
        return !ffmpeg().empty();
    }

private:
    Process ff;
    MkvPipe mkv;
    MkvPipe::Entry in;
    size_t written = 0;
    int64_t startPts = 0, given = 0;    // of the first sample we sent; stereo samples that came back
    Bytes rest;                         // bytes that came back and are not a whole sample yet

    void restart() override { ff.kill(); }

    bool start() {
        if (next >= t.samples.size()) return false;
        std::string hz = std::to_string(rate);
        if (!ff.start({ ffmpeg(), "-v", "error", "-nostdin", "-copyts", "-probesize", "32", "-analyzeduration", "0", "-f", "matroska", "-i", "pipe:0",
            "-map", "0:a", "-af", "aresample=" + hz + ":async=1:min_hard_comp=0.01:first_pts=0", "-ac", in.channels == 1 ? "1" : "2", "-ar", hz, "-f", "f32le", "pipe:1" }, Process::In | Process::OutPipe)) return false;
        ff.dontWait();
        mkv.begin(100000, { in });
        startPts = t.samples[next].pts;
        written = 0;
        given = 0;
        rest.clear();
        return true;
    }
    bool feed() {
        for (;;) {
            if (!pour(ff.in, mkv.o.b, written)) { ff.close(ff.in); return true; }
            if (written < mkv.o.b.size()) return true;
            mkv.o.b.clear();
            written = 0;
            if (next >= t.samples.size()) { ff.close(ff.in); return true; }
            if (!loadNext()) return false;
            memcpy(mkv.block(1, llround(t.sec(t.samples[next].pts - startPts) * 10000), 0, bytes.size(), true), bytes.data(), bytes.size());
            next++;
        }
    }
    bool decodeMore() override {
        if (ended || (!ff.pid && !start())) return false;
        const int channels = in.channels == 1 ? 1 : 2;
        const size_t each = channels * sizeof(float);
        while (ff.out >= 0) {
            pollfd p[2] = { { ff.in, POLLOUT, 0 }, { ff.out, POLLIN, 0 } };
            poll(p, 2, 100);
            if (p[0].revents && !feed()) break;
            if (!p[1].revents) continue;
            size_t had = rest.size();
            rest.resize(had + 65536);
            ssize_t got = ::read(ff.out, &rest[had], 65536);
            rest.resize(had + (got > 0 ? got : 0));
            if (got < 0 && (errno == EINTR || errno == EAGAIN)) continue;
            if (got <= 0) break;
            int n = (int)(rest.size() / each);
            if (!n) continue;
            work.resize((size_t)n * channels);
            memcpy(work.data(), rest.data(), n * each);
            rest.erase(rest.begin(), rest.begin() + n * each);
            if (in.channels > 4) for (float& f : work) f *= .5f;        // surround was added up into two
            push(work.data(), n, channels, llround(t.sec(startPts) * rate) + given);
            given += n;
            return true;
        }
        ended = true;
        return false;
    }
};
