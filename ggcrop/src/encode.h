// "Export to 20 MB" (the size Discord takes): re-encodes the marked part to H.264 + AAC so that the finished file is never over a size limit.
// Windows' own software encoder does the work, the same one on every PC. It only roughly hits the bit rate it is asked for, so the finished file is measured, and encoded again with a corrected rate if it is too big or wastes room.
#pragma once
#include "decode.h"
#include <mfreadwrite.h>
#include <codecapi.h>
#include <strmif.h>

static const int64_t kDiscordLimit = 20000000;  // 20.0 MB, whether a MB is counted as 1000 or 1024 KB

// steps: for each clip, every how many frames one is kept. step is the first clip's
struct FitPlan { int w = 0, h = 0, step = 1, audio = 0; double fps = 30, sec = 0; int64_t rate = 0, cap = 0; std::vector<int> steps; };
typedef std::vector<ClipRef> Clips;
inline double secOf(const ClipRef& c) { const Track& v = c.m->vt(); return std::max(.001, v.sec(c.m->frameEnd(c.E) - c.m->frame(c.S).pts)); }

struct FitInfo { std::string log; int passes = 0; bool copied = false, mutedAudio = false; int64_t size = 0; FitPlan plan; };

// colour tags as mp4 numbers: primaries, transfer, matrix, full range
struct ColorTag { int p = 1, t = 1, m = 1, full = 0; };
inline ColorTag colorOf(const Track& t, IMFMediaType* mt) {
    ColorTag c; if (t.height < 720) { c.p = c.m = 6; c.t = 1; }
    UINT32 m = MFGetAttributeUINT32(mt, MF_MT_YUV_MATRIX, 0), p = MFGetAttributeUINT32(mt, MF_MT_VIDEO_PRIMARIES, 0), f = MFGetAttributeUINT32(mt, MF_MT_TRANSFER_FUNCTION, 0);
    if (m) c.m = m == 1 ? 1 : m == 2 ? 6 : m == 3 ? 7 : 9;
    if (p) c.p = p == 2 ? 1 : p == 4 ? 5 : p == 5 ? 6 : p == 6 ? 7 : p == 9 ? 9 : c.p;
    if (f) c.t = f == 15 ? 16 : f == 16 ? 18 : f == 7 ? 13 : 1;
    c.full = MFGetAttributeUINT32(mt, MF_MT_VIDEO_NOMINAL_RANGE, 0) == MFNominalRange_0_255;
    // what the container says wins
    if (t.stsd.size() > 24 + 78) {
        const uint8_t* q = t.stsd.data() + 24 + 78, * e = t.stsd.data() + 16 + std::min<size_t>(rd32(t.stsd.data() + 16), t.stsd.size() - 16); Box b;
        while (nextBox(q, e, b)) if (b.type == fcc("colr") && b.n >= 10 && (rd32(b.p) == fcc("nclx") || rd32(b.p) == fcc("nclc"))) {
            int P = rd16(b.p + 4), T = rd16(b.p + 6), M = rd16(b.p + 8); if (P && P != 2) c.p = P; if (T && T != 2) c.t = T; if (M && M != 2) c.m = M; if (b.n >= 11) c.full = b.p[10] >> 7;
        }
    }
    return c;
}
// writes the tags into the only sample entry of a freshly encoded track
inline void tagColor(Track& t, const ColorTag& c) {
    if (t.stsd.size() < 24 + 78) return;
    Out o; o.put(t.stsd.data(), 24 + 78); const uint8_t* q = t.stsd.data() + 24 + 78, * e = t.stsd.data() + t.stsd.size(); Box b;
    while (nextBox(q, e, b)) if (b.type != fcc("colr")) o.put(b.start, b.full);
    size_t x = o.open("colr"); o.put("nclx", 4); o.u16(c.p); o.u16(c.t); o.u16(c.m); o.u8(c.full << 7); o.close(x);
    o.set32(0, (uint32_t)o.b.size()); o.set32(16, (uint32_t)o.b.size() - 16); t.stsd = o.b;
}

// limit 0: no size limit, as good as it gets
inline FitPlan planFit(const Clips& c, int64_t limit) {
    FitPlan p; double n = 0, src = 0, w = 0, h = 0; bool avc = true, snd = false;
    struct Shape { double w, h, sec; }; std::vector<Shape> shapes;
    for (auto& r : c) {
        const Track& v = r.m->vt(); double sec = secOf(r), a, b; p.sec += sec; n += r.E - r.S + 1; snd |= r.m->a >= 0; avc &= v.codec == fcc("avc1") || v.codec == fcc("avc3");
        for (int i = r.S; i <= r.E; i++) src += r.m->frame(i).size * 8.0;
        p.steps.push_back(std::max(1, (int)ceil((r.E - r.S + 1) / sec / (limit ? 61 : 121))));
        shownSize(v, a, b); bool had = false;
        for (auto& s : shapes) if (fabs(a / b / (s.w / s.h) - 1) < .01) { had = true; s.sec += sec; if (a > s.w) { s.w = a; s.h = b; } break; }
        if (!had) shapes.push_back({ a, b, sec });
    }
    // the picture takes the shape most of the running time has
    double top = -1; for (auto& s : shapes) if (s.sec > top + 1e-6) { top = s.sec; w = s.w; h = s.h; }
    double fps = n / p.sec, total = limit * 8.0 * .985 / p.sec; src /= p.sec;
    auto outFps = [&]() { double q = 0; for (size_t i = 0; i < c.size(); i++) q += (double)(c[i].E - c[i].S + 1) / p.steps[i]; p.fps = q / p.sec; p.step = p.steps[0]; }; outFps();
    if (snd) p.audio = !limit ? 192000 : total < 900e3 ? 96000 : total < 2500e3 ? 128000 : 192000;
    p.cap = (int64_t)std::min(60e6, src * (avc ? 1.6 : 2.5) + 300e3);       // more than this gains nothing over the source
    if (!limit) {
        double k = std::min(1.0, 4096 / std::max(w, h)); p.w = std::max(64, (int)(w * k / 2 + .5) * 2); p.h = std::max(64, (int)(h * k / 2 + .5) * 2);
        p.rate = p.cap = (int64_t)std::min(80e6, std::max((double)p.cap, .15 * p.w * p.h * p.fps)); return p;
    }
    double room = total - p.audio - p.fps * 16 * 8;                         // 16 bytes a frame of file overhead
    p.rate = (int64_t)std::min<double>(room, (double)p.cap);
    // big pictures need bits: take the largest size that still looks fine, and give up 60 fps before going below 720
    double need = std::min(.05, src / (w * h * fps) * .6), longest = std::max(w, h), shortest = std::min(w, h);
    static const int steps[] = { 1440, 1080, 900, 720, 540, 480, 360, 240 };
    auto pick = [&]() { double k = std::min(1.0, 2560 / longest); for (int s : steps) { if (p.rate / (w * k * h * k * p.fps) >= need) break; if (s < shortest * k) k = s / shortest; } return k; };
    double k = pick(); if (k * shortest < 700 && k < .99 && p.fps > 40) { for (size_t i = 0; i < c.size(); i++) if ((c[i].E - c[i].S + 1) / secOf(c[i]) / p.steps[i] > 40) p.steps[i] *= 2; outFps(); k = pick(); }
    p.w = std::max(64, (int)(w * k / 2 + .5) * 2); p.h = std::max(64, (int)(h * k / 2 + .5) * 2);
    return p;
}

// the pictures of one clip, in order
struct ClipFeed {
    const ClipRef c; VideoDec d; const Track& v; int base, turn, r = -1; Ref<IMFSample> s; bool haveFirst = false; std::atomic<bool>& cancel;
    ClipFeed(const ClipRef& c, std::atomic<bool>& x) : c(c), d(*c.m), v(c.m->vt()), base(v.vis0), turn(turns(v)), cancel(x) {}
    ~ClipFeed() { s.reset(); }
    bool open() { if (!d.openAny()) return false; d.next = keyFor(v, base + c.S); return true; }
    int advance() {       // next decoded frame inside the cut; 0 = no more
        for (;;) {
            if (cancel) return 0;
            int g = d.step(s, r);
            if (g < 0 && !haveFirst && d.hw) { if (!d.open(false)) return -1; d.next = keyFor(v, base + c.S); continue; }
            if (g < 0) return -1; if (g == 2) return 0; if (g != 1) continue;
            if (r > base + c.E) return 0;
            if (r >= base + c.S) { haveFirst = true; return 1; }
        }
    }
};

// from one clip's kind of YUV to another's (matrix and range), 8 bits
inline void recolor(std::vector<uint8_t>& nv, int w, int h, const ColorTag& a, const ColorTag& b) {
    auto coef = [](int m, double& kr, double& kb) { if (m == 1) { kr = .2126; kb = .0722; } else if (m == 9 || m == 10) { kr = .2627; kb = .0593; } else { kr = .299; kb = .114; } };
    double r0, b0, r1, b1; coef(a.m, r0, b0); coef(b.m, r1, b1); if (r0 == r1 && a.full == b.full) return;
    double g0 = 1 - r0 - b0, g1 = 1 - r1 - b1, ya = a.full ? 1 : 255 / 219., ca = a.full ? 1 : 255 / 224., yb = b.full ? 1 : 219 / 255., cb = b.full ? 1 : 224 / 255.; int oa = a.full ? 0 : 16, ob = b.full ? 0 : 16;
    double Rv = 2 * (1 - r0), Bu = 2 * (1 - b0), Gu = -Bu * b0 / g0, Gv = -Rv * r0 / g0;        // what one step of U and V adds to R, G and B
    double Yu = b1 * Bu + g1 * Gu, Yv = r1 * Rv + g1 * Gv, Uu = (Bu - Yu) / (2 * (1 - b1)), Uv = -Yv / (2 * (1 - b1)), Vu = -Yu / (2 * (1 - r1)), Vv = (Rv - Yv) / (2 * (1 - r1));
    auto cl = [](double q) { int i = (int)(q + .5); return (uint8_t)(i < 0 ? 0 : i > 255 ? 255 : i); };
    uint8_t* uv = nv.data() + (size_t)w * h;
    for (int y = 0; y < h; y += 2) for (int x = 0; x < w; x += 2) {
        uint8_t* c = uv + (size_t)(y / 2) * w + x; double u = (c[0] - 128) * ca, v = (c[1] - 128) * ca, add = Yu * u + Yv * v;
        for (int k = 0; k < 4; k++) { uint8_t& q = nv[(size_t)(y + k / 2) * w + x + (k & 1)]; q = cl(((q - oa) * ya + add) * yb + ob); }
        c[0] = cl((Uu * u + Uv * v) * cb + 128); c[1] = cl((Vu * u + Vv * v) * cb + 128);
    }
}

// one encoding run into a plain mp4, the clips one after the other
inline bool encodeRun(const Clips& clips, const FitPlan& p, const std::wstring& path, ColorTag& color, bool& noSound, std::atomic<int>& permille, std::atomic<bool>& cancel, std::wstring& err) {
    auto cant = [&](const Movie& m) { err = clips.size() < 2 ? L"Windows can't decode this video, so it can't be encoded either." : L"Windows can't decode " + m.path.substr(m.path.find_last_of(L"\\/") + 1) + L", so it can't be encoded."; };
    size_t n = clips.size(), ci = 0; cant(*clips[0].m);
    std::unique_ptr<ClipFeed> f(new ClipFeed(clips[0], cancel)); if (!f->open()) return false;
    int got = f->advance(); if (cancel) { err = L"Canceled."; return false; } if (got != 1) return false;
    color = colorOf(f->v, f->d.d.type.p);

    std::vector<double> start(n + 1); for (size_t i = 0; i < n; i++) start[i + 1] = start[i] + (n == 1 ? p.sec : secOf(clips[i]));
    std::vector<std::unique_ptr<AudioDec>> au(n); int arate = 44100; bool a = false;
    for (size_t i = 0; i < n; i++) {
        const Movie& m = *clips[i].m; if (m.a < 0) continue; std::unique_ptr<AudioDec> d(new AudioDec(m)); if (!d->open()) { noSound = true; continue; }
        double t = m.timeOf(clips[i].S); d->seek(t); std::vector<float> q(2); d->read(llround(t * d->rate), 1, q.data()); if (d->rate != 44100) arate = 48000; au[i] = std::move(d); a = true;
    }

    err = L"Windows' H.264 encoder did not start.";
    Ref<IMFAttributes> at; MFCreateAttributes(at.out(), 4); at->SetGUID(MF_TRANSCODE_CONTAINERTYPE, MFTranscodeContainerType_MPEG4); at->SetUINT32(MF_SINK_WRITER_DISABLE_THROTTLING, 0);    Ref<IMFSinkWriter> w; if (FAILED(MFCreateSinkWriterFromURL(path.c_str(), 0, at.p, w.out()))) return false;
    Ref<IMFMediaType> o, i, ao, ai; DWORD vs = 0, as = 0; UINT32 fn = 30, fd = 1; MFAverageTimePerFrameToFrameRate((UINT64)llround(1e7 / p.fps), &fn, &fd);
    MFCreateMediaType(o.out()); MFCreateMediaType(i.out());
    for (IMFMediaType* t : { o.p, i.p }) {
        t->SetGUID(MF_MT_MAJOR_TYPE, MFMediaType_Video); t->SetUINT32(MF_MT_INTERLACE_MODE, MFVideoInterlace_Progressive);
        MFSetAttributeSize(t, MF_MT_FRAME_SIZE, p.w, p.h); MFSetAttributeRatio(t, MF_MT_FRAME_RATE, fn, fd); MFSetAttributeRatio(t, MF_MT_PIXEL_ASPECT_RATIO, 1, 1);
        t->SetUINT32(MF_MT_VIDEO_NOMINAL_RANGE, color.full ? MFNominalRange_0_255 : MFNominalRange_16_235);
        t->SetUINT32(MF_MT_YUV_MATRIX, color.m == 1 ? 1 : color.m == 9 ? 4 : 2);
    }
    o->SetGUID(MF_MT_SUBTYPE, MFVideoFormat_H264); o->SetUINT32(MF_MT_AVG_BITRATE, (UINT32)p.rate); o->SetUINT32(MF_MT_MPEG2_PROFILE, 100);
    i->SetGUID(MF_MT_SUBTYPE, MFVideoFormat_NV12); i->SetUINT32(MF_MT_DEFAULT_STRIDE, p.w);
    Ref<IMFAttributes> enc; MFCreateAttributes(enc.out(), 6);
    // measured against the other modes: this one gives the best picture and stays closest to the rate
    enc->SetUINT32(CODECAPI_AVEncCommonRateControlMode, eAVEncCommonRateControlMode_PeakConstrainedVBR); enc->SetUINT32(CODECAPI_AVEncCommonMeanBitRate, (UINT32)p.rate); enc->SetUINT32(CODECAPI_AVEncCommonMaxBitRate, (UINT32)(p.rate * 2));
    enc->SetUINT32(CODECAPI_AVEncCommonQualityVsSpeed, 80); enc->SetUINT32(CODECAPI_AVEncMPVGOPSize, (UINT32)std::max(1., p.fps * 4)); enc->SetUINT32(CODECAPI_AVEncMPVDefaultBPictureCount, 2);
    if (FAILED(w->AddStream(o.p, &vs)) || FAILED(w->SetInputMediaType(vs, i.p, enc.p))) return false;
    if (a) {
        MFCreateMediaType(ao.out()); MFCreateMediaType(ai.out());
        for (IMFMediaType* t : { ao.p, ai.p }) { t->SetGUID(MF_MT_MAJOR_TYPE, MFMediaType_Audio); t->SetUINT32(MF_MT_AUDIO_BITS_PER_SAMPLE, 16); t->SetUINT32(MF_MT_AUDIO_SAMPLES_PER_SECOND, arate); t->SetUINT32(MF_MT_AUDIO_NUM_CHANNELS, 2); }
        ao->SetGUID(MF_MT_SUBTYPE, MFAudioFormat_AAC); ao->SetUINT32(MF_MT_AUDIO_AVG_BYTES_PER_SECOND, p.audio / 8);
        ai->SetGUID(MF_MT_SUBTYPE, MFAudioFormat_PCM); ai->SetUINT32(MF_MT_AUDIO_BLOCK_ALIGNMENT, 4); ai->SetUINT32(MF_MT_AUDIO_AVG_BYTES_PER_SECOND, arate * 4);
        if (FAILED(w->AddStream(ao.p, &as)) || FAILED(w->SetInputMediaType(as, ai.p, 0))) { err = L"Windows' AAC encoder did not start."; return false; }
    }
    if (FAILED(w->BeginWriting())) return false;

    auto send = [&](DWORD st, const void* data, size_t n, int64_t t, int64_t dur) {
        Ref<IMFMediaBuffer> b; Ref<IMFSample> q; BYTE* x; if (FAILED(MFCreateMemoryBuffer((DWORD)n, b.out())) || FAILED(b->Lock(&x, 0, 0))) return false;
        memcpy(x, data, n); b->Unlock(); b->SetCurrentLength((DWORD)n); MFCreateSample(q.out()); q->AddBuffer(b.p); q->SetSampleTime(t); q->SetSampleDuration(dur);
        return SUCCEEDED(w->WriteSample(st, q.p));
    };
    err = L"Encoding failed.";
    int64_t apos = 0, aend = llround(start[n] * arate); size_t si = 0;      // si: the clip whose sound is being sent
    auto sound = [&](double until) {
        while (a && apos < aend && apos < until * arate) {
            while (si + 1 < clips.size() && apos >= llround(start[si + 1] * arate)) si++;
            AudioDec* d = au[si].get(); int64_t in = apos - llround(start[si] * arate); double from = clips[si].m->timeOf(clips[si].S);
            int n = (int)std::min<int64_t>(1024, llround(start[si + 1] * arate) - apos); std::vector<int16_t> pcm((size_t)n * 2); std::vector<float> f;
            auto put = [&](int k, float l, float rr) { pcm[k * 2] = (int16_t)(std::max(-1.f, std::min(1.f, l)) * 32767); pcm[k * 2 + 1] = (int16_t)(std::max(-1.f, std::min(1.f, rr)) * 32767); };
            if (!d) {}      // a clip without sound among others that have some
            else if (d->rate == arate) { f.resize((size_t)n * 2); d->read(llround(from * arate) + in, n, f.data()); for (int k = 0; k < n; k++) put(k, f[k * 2], f[k * 2 + 1]); }
            else {
                double q0 = (from + (double)in / arate) * d->rate, step = (double)d->rate / arate; int64_t b0 = (int64_t)floor(q0); int cnt = (int)(n * step) + 3; f.resize((size_t)cnt * 2); d->read(b0, cnt, f.data());
                for (int k = 0; k < n; k++) { double q = q0 - b0 + k * step; int j = (int)q; float u = (float)(q - j); put(k, f[j * 2] * (1 - u) + f[j * 2 + 2] * u, f[j * 2 + 1] * (1 - u) + f[j * 2 + 3] * u); }
            }
            if (!send(as, pcm.data(), pcm.size() * 2, apos * 10000000 / arate, (int64_t)n * 10000000 / arate)) return false;
            apos += n;
        }
        return true;
    };
    std::vector<uint8_t> nv, part; int64_t done = 0, all = 0; for (auto& c : clips) all += c.E - c.S + 1;
    for (;;) {
        const Movie& m = *clips[ci].m; const Track& v = m.vt(); int S = clips[ci].S, E = clips[ci].E, step = p.steps[ci]; int64_t t0 = m.frame(S).pts; bool sent = false;
        auto ticks = [&](int64_t pts) { return llround((start[ci] + (double)(pts - t0) / v.ts) * 1e7); };
        // where this clip's picture goes: the whole frame, or centered with black around it
        double cw, ch; shownSize(v, cw, ch); double k = std::min(p.w / cw, p.h / ch); int w1 = std::min(p.w, (int)(cw * k / 2 + .5) * 2), h1 = std::min(p.h, (int)(ch * k / 2 + .5) * 2);
        if (n == 1 || fabs(cw / ch * p.h / p.w - 1) < .01) { w1 = p.w; h1 = p.h; } w1 = std::max(2, w1); h1 = std::max(2, h1);
        ColorTag own = got == 1 ? colorOf(v, f->d.d.type.p) : color;
        while (got == 1) {
            int i = f->r - f->base;
            if ((i - S) % step == 0) {
                if (w1 == p.w && h1 == p.h) { if (!sampleNV12(f->s.p, f->d.d.type.p, p.w, p.h, f->turn, nv)) return false; if (ci) recolor(nv, p.w, p.h, own, color); }
                else {
                    if (!sampleNV12(f->s.p, f->d.d.type.p, w1, h1, f->turn, part)) return false; recolor(part, w1, h1, own, color);
                    nv.assign((size_t)p.w * p.h * 3 / 2, 128); std::fill(nv.begin(), nv.begin() + (size_t)p.w * p.h, (uint8_t)(color.full ? 0 : 16)); int x0 = (p.w - w1) / 4 * 2, y0 = (p.h - h1) / 4 * 2;
                    for (int y = 0; y < h1; y++) memcpy(&nv[(size_t)(y + y0) * p.w + x0], &part[(size_t)y * w1], w1);
                    for (int y = 0; y < h1 / 2; y++) memcpy(&nv[(size_t)p.w * p.h + (size_t)(y + y0 / 2) * p.w + x0], &part[(size_t)w1 * h1 + (size_t)y * w1], w1);
                }
                int last = std::min(E, i + step - 1); int64_t t = ticks(m.frame(i).pts), e = ticks(m.frameEnd(last));
                if (!sound(start[ci] + v.sec(m.frame(i).pts - t0) + .2) || !send(vs, nv.data(), nv.size(), t, e - t)) return false; sent = true;
            }
            permille = (int)((done + i - S + 1) * 990 / all);
            got = f->advance();
        }
        if (cancel) { err = L"Canceled."; return false; }
        if (got < 0 || !sent) { if (n > 1) cant(m); else err = L"Part of this video can't be decoded."; return false; }
        done += E - S + 1; if (++ci == n) break;
        f.reset(new ClipFeed(clips[ci], cancel)); got = f->open() ? f->advance() : -1;
    }
    f.reset();
    if (!sound(1e30) || FAILED(w->Finalize())) return false;
    err.clear(); return true;
}

inline int64_t fileSize(const std::wstring& p) { InFile f; return f.open(p) ? f.size : -1; }

// can the marked part simply be copied? Only if every player shows it right and nothing has to be hidden at its start
inline bool copyFits(const Movie& m, int S, int E, int64_t limit) {
    const Track& v = m.vt(); int k = keyFor(v, v.vis0 + S), sound = 0;
    if (v.codec != fcc("avc1") || v.extra.size() < 4 || v.extra[1] > 100 || turns(v) || (int)v.ord[v.vis0 + S] != k) return false;
    for (auto& t : m.tracks) if (t.type == 'a') { sound++; if (t.codec != fcc("mp4a") || t.oti != 0x40) return false; }
    if (sound > 1 || (!m.ftyp.empty() && rd32(&m.ftyp[8]) == fcc("qt  "))) return false;
    int64_t n = 0; for (int i = S; i <= E; i++) n += m.frame(i).size;
    return n < limit;
}

// limit 0: no limit, one good pass. That is what Export does with clips that can't be joined as they are
inline bool exportFit(const Clips& clips, const std::wstring& out, int64_t limit, std::atomic<int>& permille, std::atomic<int>& pass, std::atomic<bool>& cancel, std::wstring& err, FitInfo& info, bool allowCopy = true) {
    wchar_t dir[MAX_PATH + 1], n1[MAX_PATH], n2[MAX_PATH]; GetTempPathW(MAX_PATH, dir);
    if (!GetTempFileNameW(dir, L"ggc", 0, n1) || !GetTempFileNameW(dir, L"ggc", 0, n2)) { err = L"Can't write to the temp folder."; return false; }
    std::wstring raw = n1, done = n2, best; int64_t bestSize = -1; bool ok = false; std::atomic<int> dummy{ 0 };
    auto clean = [&](const std::wstring& p) { if (!p.empty()) DeleteFileW(p.c_str()); };
    clean(done);
    if (allowCopy && limit && clips.size() == 1 && copyFits(*clips[0].m, clips[0].S, clips[0].E, limit)) {
        if (exportCut(clips, done, dummy, cancel, err) && (bestSize = fileSize(done)) > 0 && bestSize <= limit) { best = done; info.copied = true; }
        else clean(done);
        if (cancel) { clean(done); clean(raw); return false; }
    }
    if (best.empty()) {
        FitPlan p = planFit(clips, limit); if (!limit) limit = INT64_MAX; if (p.rate < p.cap && p.rate > 90000) p.rate = (int64_t)(p.rate * .91); info.plan = p;     // the encoder tends to overshoot
        if (p.rate < 80000) { wchar_t b[96]; swprintf(b, 96, L"Too long for %.1f MB. Mark %.0f minutes or less.", limit / 1e6, floor(limit * 8 / 200e3 / 60)); err = b; clean(raw); return false; }
        for (int tries = 0; tries < 7; tries++) {
            pass = tries + 1; permille = 0; ColorTag c; info.mutedAudio = false; err.clear();
            if (!encodeRun(clips, p, raw, c, info.mutedAudio, permille, cancel, err)) break;
            info.passes = tries + 1;
            std::wstring cand = done + std::to_wstring(tries); int64_t size;
            {   // wrap it again: index first, colours tagged, times exact
                Movie k; if (!openMovie(k, raw)) { err = L"Encoding failed."; break; }
                Track& kv = k.tracks[k.v]; int64_t first = k.frame(0).pts; for (auto& q : kv.s) { q.pts -= first; q.dts -= first; }    // Windows starts the picture a frame or two late
                tagColor(kv, c);
                if (!exportCut(k, 0, k.frames() - 1, cand, dummy, cancel, err)) break;
                size = fileSize(cand);
                char b[96]; snprintf(b, 96, " %dx%d@%lldk->%lld", p.w, p.h, (long long)p.rate / 1000, (long long)size); info.log += b;
            }
            double grew = bestSize > 0 ? (double)size / bestSize : 9;
            if (size > 0 && size <= limit && size > bestSize) { clean(best); best = cand; bestSize = size; info.plan = p; } else clean(cand);
            // done when it is close, when more bits gain nothing, or when asking for more no longer makes it bigger
            if (size <= limit && (size >= limit * .95 || p.rate >= p.cap || grew < 1.03 || (tries >= 2 && size >= limit * .9) || tries >= 4)) break;
            // correct by what the picture alone may weigh
            double other = p.audio / 8. * p.sec + p.fps * p.sec * 16, was = std::max(1., size - other), may = std::max(1., limit * .975 - other), asked = p.rate * p.sec / 8;
            if (size > limit && was > asked * 1.35) {
                // grainy pictures hit the encoder's coarsest setting and stay big whatever rate it is given: make them smaller instead
                double k = std::max(.5, std::min(.93, sqrt(may / was))); p.w = std::max(64, (int)(p.w * k / 2 + .5) * 2); p.h = std::max(64, (int)(p.h * k / 2 + .5) * 2);
                p.rate = std::min<int64_t>(p.cap, (int64_t)(may * 8 / p.sec * .95)); continue;
            }
            p.rate = std::min<int64_t>(p.cap, (int64_t)(p.rate * std::max(.2, std::min(2.5, may / was)) * (size > limit && tries ? .97 : 1.)));
        }
        if (best.empty() && err.empty()) err = L"Can't get it small enough. Mark a shorter part.";
    }
    clean(raw);
    if (cancel) { clean(best); err = L"Canceled."; return false; }
    if (!best.empty()) {
        err.clear(); ok = MoveFileExW(best.c_str(), out.c_str(), MOVEFILE_COPY_ALLOWED) != 0;
        if (!ok) { err = L"Can't write to this folder."; clean(best); }
        info.size = bestSize;
    }
    permille = 1000; return ok;
}
inline bool exportFit(const Movie& m, int S, int E, const std::wstring& out, int64_t limit, std::atomic<int>& permille, std::atomic<int>& pass, std::atomic<bool>& cancel, std::wstring& err, FitInfo& info, bool allowCopy = true) {
    return exportFit(Clips{ { &m, S, E } }, out, limit, permille, pass, cancel, err, info, allowCopy);
}
