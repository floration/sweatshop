// Turns samples into pictures and sound, with the decoders built into Windows (Media Foundation). Linux has its own in
// linux\decode.h
#pragma once
#include "movie.h"
#include "picture.h"
#include "soundtrack.h"
#include <initguid.h>
#include <d3d11.h>
#include <d3d10.h>
#include <mfapi.h>
#include <mfidl.h>
#include <mftransform.h>
#include <mferror.h>
#include <mfobjects.h>
#include <memory>
#include <mutex>

template <class T> struct Ref {     // a COM pointer that releases itself
    T* p = 0;
    Ref() {}
    Ref(const Ref& o) : p(o.p) { if (p) p->AddRef(); }
    Ref(Ref&& o) noexcept : p(o.p) { o.p = 0; }
    Ref& operator=(Ref o) noexcept { std::swap(p, o.p); return *this; }
    ~Ref() { reset(); }
    void reset() { if (T* old = p) { p = 0; old->Release(); } }
    T** out() { reset(); return &p; }
    T* operator->() const { return p; }
    explicit operator bool() const { return p != 0; }
    template <class U> bool as(Ref<U>& o) const { return SUCCEEDED(p->QueryInterface(__uuidof(U), (void**)o.out())); }
};

inline Ref<IMFMediaType> mediaType(const GUID& major, const GUID& sub) {
    Ref<IMFMediaType> t;
    MFCreateMediaType(t.out());
    t->SetGUID(MF_MT_MAJOR_TYPE, major);
    t->SetGUID(MF_MT_SUBTYPE, sub);
    return t;
}
inline Ref<IMFMediaType> videoType(const GUID& sub, int w, int h, UINT32 fpsNum, UINT32 fpsDen, UINT32 interlace) {
    auto t = mediaType(MFMediaType_Video, sub);
    MFSetAttributeSize(t.p, MF_MT_FRAME_SIZE, w, h);
    MFSetAttributeRatio(t.p, MF_MT_FRAME_RATE, fpsNum, fpsDen);
    MFSetAttributeRatio(t.p, MF_MT_PIXEL_ASPECT_RATIO, 1, 1);
    t->SetUINT32(MF_MT_INTERLACE_MODE, interlace);
    return t;
}
inline Ref<IMFMediaType> audioType(const GUID& sub, int rate, int channels) {
    auto t = mediaType(MFMediaType_Audio, sub);
    t->SetUINT32(MF_MT_AUDIO_SAMPLES_PER_SECOND, rate);
    t->SetUINT32(MF_MT_AUDIO_NUM_CHANNELS, channels);
    t->SetUINT32(MF_MT_AUDIO_BITS_PER_SAMPLE, 16);
    return t;
}

// a new sample of n bytes, filled by f(pointer)
template <class F> Ref<IMFSample> makeSample(size_t n, int64_t time, int64_t dur, F fill) {
    Ref<IMFMediaBuffer> b;
    Ref<IMFSample> s;
    BYTE* p;
    if (FAILED(MFCreateMemoryBuffer((DWORD)std::max<size_t>(1, n), b.out())) || FAILED(b->Lock(&p, 0, 0))) return s;
    bool ok = fill(p);
    b->Unlock();
    b->SetCurrentLength((DWORD)n);
    if (!ok || FAILED(MFCreateSample(s.out()))) return s;
    s->AddBuffer(b.p);
    s->SetSampleTime(time);
    s->SetSampleDuration(dur);
    return s;
}

// ---------------------------------------------------------------- any decoder

struct Decoder {
    enum Result { Broken = -1, NeedsMore, Got };
    Ref<IMFTransform> t;
    Ref<IMFMediaType> type;         // of what comes out
    Ref<IMFSample> spare;           // an output buffer that was not needed yet
    DWORD in = 0, out = 0;
    bool video = false;

    bool pickOutput() {
        spare.reset();
        const GUID* wanted[] = { video ? &MFVideoFormat_NV12 : &MFAudioFormat_PCM, video ? &MFVideoFormat_P010 : &MFAudioFormat_Float };
        for (const GUID* want : wanted) for (DWORD i = 0;; i++) {
            Ref<IMFMediaType> c;
            GUID sub;
            if (FAILED(t->GetOutputAvailableType(out, i, c.out()))) break;
            if (FAILED(c->GetGUID(MF_MT_SUBTYPE, &sub)) || sub != *want) continue;
            if (sub == MFAudioFormat_PCM && MFGetAttributeUINT32(c.p, MF_MT_AUDIO_BITS_PER_SAMPLE, 16) != 16) continue;
            if (FAILED(t->SetOutputType(out, c.p, 0))) return false;
            type = c;
            return true;
        }
        return false;
    }
    bool start(IMFActivate* a, IMFMediaType* input, IUnknown* gpu) {
        if (FAILED(a->ActivateObject(__uuidof(IMFTransform), (void**)t.out()))) return false;
        in = out = 0;
        DWORD ins, outs;
        if (SUCCEEDED(t->GetStreamIDs(1, &ins, 1, &outs))) { in = ins; out = outs; }
        if (gpu) {
            Ref<IMFAttributes> at;
            UINT32 aware = 0;
            if (SUCCEEDED(t->GetAttributes(at.out())) && at) at->GetUINT32(MF_SA_D3D11_AWARE, &aware);
            if (!aware || FAILED(t->ProcessMessage(MFT_MESSAGE_SET_D3D_MANAGER, (ULONG_PTR)gpu))) return false;
        }
        if (FAILED(t->SetInputType(in, input, 0))) return false;
        pickOutput();
        t->ProcessMessage(MFT_MESSAGE_NOTIFY_BEGIN_STREAMING, 0);
        t->ProcessMessage(MFT_MESSAGE_NOTIFY_START_OF_STREAM, 0);
        return true;
    }
    bool open(bool isVideo, IMFMediaType* input, IUnknown* gpu) {
        video = isVideo;
        MFT_REGISTER_TYPE_INFO info = { video ? MFMediaType_Video : MFMediaType_Audio };
        input->GetGUID(MF_MT_SUBTYPE, &info.guidSubtype);
        IMFActivate** list = 0;
        UINT32 n = 0;
        if (FAILED(MFTEnumEx(video ? MFT_CATEGORY_VIDEO_DECODER : MFT_CATEGORY_AUDIO_DECODER, MFT_ENUM_FLAG_SYNCMFT | MFT_ENUM_FLAG_LOCALMFT | MFT_ENUM_FLAG_SORTANDFILTER, &info, 0, &list, &n))) return false;
        bool ok = false;
        for (UINT32 i = 0; i < n; i++) {
            if (!ok) ok = start(list[i], input, gpu);
            list[i]->Release();
        }
        CoTaskMemFree(list);
        if (!ok) t.reset();
        return ok;
    }

    // Got = taken, NeedsMore = full, pull first
    Result feed(IMFSample* s) {
        HRESULT hr = t->ProcessInput(in, s, 0);
        return SUCCEEDED(hr) ? Got : hr == MF_E_NOTACCEPTING ? NeedsMore : Broken;
    }
    Result pull(Ref<IMFSample>& s) {
        for (int tries = 0; tries < 8; tries++) {
            MFT_OUTPUT_STREAM_INFO info = {};
            t->GetOutputStreamInfo(out, &info);
            bool ours = !(info.dwFlags & (MFT_OUTPUT_STREAM_PROVIDES_SAMPLES | MFT_OUTPUT_STREAM_CAN_PROVIDE_SAMPLES));
            if (ours && !spare) {
                Ref<IMFMediaBuffer> b;
                if (FAILED(MFCreateMemoryBuffer(std::max<DWORD>(info.cbSize, 65536), b.out())) || FAILED(MFCreateSample(spare.out()))) return Broken;
                spare->AddBuffer(b.p);
            }
            MFT_OUTPUT_DATA_BUFFER b = { out, ours ? spare.p : 0 };
            DWORD status = 0;
            HRESULT hr = t->ProcessOutput(0, 1, &b, &status);
            if (b.pEvents) b.pEvents->Release();
            if (SUCCEEDED(hr) && b.pSample) {
                if (ours) s = std::move(spare);
                else { s.reset(); s.p = b.pSample; }
                return Got;
            }
            if (!ours && b.pSample) b.pSample->Release();
            if (hr == MF_E_TRANSFORM_NEED_MORE_INPUT) return NeedsMore;
            bool changed = hr == MF_E_TRANSFORM_STREAM_CHANGE || hr == MF_E_TRANSFORM_TYPE_NOT_SET || (b.dwStatus & MFT_OUTPUT_DATA_BUFFER_FORMAT_CHANGE);
            if (changed ? !pickOutput() : FAILED(hr)) return Broken;
        }
        return Broken;
    }
    void flush() { t->ProcessMessage(MFT_MESSAGE_COMMAND_FLUSH, 0); t->ProcessMessage(MFT_MESSAGE_NOTIFY_START_OF_STREAM, 0); }
    void drain() { t->ProcessMessage(MFT_MESSAGE_NOTIFY_END_OF_STREAM, 0); t->ProcessMessage(MFT_MESSAGE_COMMAND_DRAIN, 0); }
};

// ---------------------------------------------------------------- the graphics card

struct Gpu {
    Ref<ID3D11Device> dev;
    Ref<IMFDXGIDeviceManager> manager;

    bool open() {
        D3D_FEATURE_LEVEL levels[] = { D3D_FEATURE_LEVEL_11_1, D3D_FEATURE_LEVEL_11_0, D3D_FEATURE_LEVEL_10_1, D3D_FEATURE_LEVEL_10_0 };
        if (FAILED(D3D11CreateDevice(0, D3D_DRIVER_TYPE_HARDWARE, 0, D3D11_CREATE_DEVICE_VIDEO_SUPPORT, levels, 4, D3D11_SDK_VERSION, dev.out(), 0, 0))) return false;
        Ref<ID3D10Multithread> mt;
        if (dev.as(mt)) mt->SetMultithreadProtected(TRUE);
        UINT token;
        return SUCCEEDED(MFCreateDXGIDeviceManager(&token, manager.out())) && SUCCEEDED(manager->ResetDevice(dev.p, token));
    }
};
// All decoders share one device, making it takes longer than opening a video. Empty if there is none
inline Ref<IMFDXGIDeviceManager> sharedGpu() {
    static std::mutex mu;
    static Gpu& g = *new Gpu;       // never freed: COM is already gone when statics are
    std::lock_guard<std::mutex> l(mu);
    if (g.dev && FAILED(g.dev->GetDeviceRemovedReason())) g = Gpu();       // the driver was restarted
    if (!g.manager && !g.open()) g = Gpu();
    return g.manager;
}

// ---------------------------------------------------------------- decoded frames

// Opens decoded frames for reading. One of these is kept per decoder, so its buffers are reused
struct FrameReader {
    Ref<ID3D11Texture2D> staging;   // frames on the graphics card are copied here first
    std::vector<uint8_t> eight;     // 10 bit frames, brought down to 8
    FrameScaler scaler;

    // calls use(yuv) while the frame is open
    template <class F> bool open(IMFSample* s, IMFMediaType* type, F use) {
        Ref<IMFMediaBuffer> b;
        if (FAILED(s->GetBufferByIndex(0, b.out()))) return false;
        UINT32 w = 0, h = 0;
        MFGetAttributeSize(type, MF_MT_FRAME_SIZE, &w, &h);
        GUID sub;
        type->GetGUID(MF_MT_SUBTYPE, &sub);
        bool ten = sub == MFVideoFormat_P010;

        Ref<IMFDXGIBuffer> onGpu;
        Ref<IMF2DBuffer> flat;
        BYTE* p = 0;
        LONG pitch = 0;
        if (b.as(onGpu)) {
            D3D11_MAPPED_SUBRESOURCE map;
            D3D11_TEXTURE2D_DESC d;
            Ref<ID3D11DeviceContext> ctx;
            if (!fetch(onGpu.p, ctx, map, d)) return false;
            show((uint8_t*)map.pData, map.RowPitch, d.Height, type, ten, use);
            ctx->Unmap(staging.p, 0);
        } else if (b.as(flat) && SUCCEEDED(flat->Lock2D(&p, &pitch))) {
            show(p, pitch, h, type, ten, use);
            flat->Unlock2D();
        } else {
            DWORD len = 0;
            if (FAILED(b->Lock(&p, 0, &len))) return false;
            pitch = MFGetAttributeUINT32(type, MF_MT_DEFAULT_STRIDE, w * (ten ? 2 : 1));
            bool whole = len >= (DWORD)pitch * h * 3 / 2;
            if (whole) show(p, pitch, h, type, ten, use);
            b->Unlock();
            return whole;
        }
        return true;
    }

    // w, h: the size after turning
    bool toScreen(IMFSample* s, IMFMediaType* type, int w, int h, int turns, Picture& pic) {
        return open(s, type, [&](const Yuv& f) {
            UINT32 matrix = MFGetAttributeUINT32(type, MF_MT_YUV_MATRIX, 0);
            bool full = MFGetAttributeUINT32(type, MF_MT_VIDEO_NOMINAL_RANGE, 0) == MFNominalRange_0_255;
            double kr = .2126, kb = .0722;                                                          // BT.709
            if (matrix == MFVideoTransferMatrix_BT601 || (!matrix && f.h < 720)) { kr = .299; kb = .114; }
            else if (matrix == 4 || matrix == 5) { kr = .2627; kb = .0593; }                        // BT.2020
            pic.w = w;
            pic.h = h;
            pic.px.resize((size_t)w * h);
            scaler.toRgb(f, ToRgb(kr, kb, full), w, h, turns, pic.px.data());
        });
    }
    bool toEncoder(IMFSample* s, IMFMediaType* type, int w, int h, int turns, uint8_t* out) {
        return open(s, type, [&](const Yuv& f) { scaler.toNv12(f, w, h, turns, out); });
    }

private:
    bool fetch(IMFDXGIBuffer* b, Ref<ID3D11DeviceContext>& ctx, D3D11_MAPPED_SUBRESOURCE& map, D3D11_TEXTURE2D_DESC& d) {
        Ref<ID3D11Texture2D> tex;
        Ref<ID3D11Device> dev;
        UINT slice = 0;
        if (FAILED(b->GetResource(__uuidof(ID3D11Texture2D), (void**)tex.out())) || FAILED(b->GetSubresourceIndex(&slice))) return false;
        tex->GetDesc(&d);
        tex->GetDevice(dev.out());
        dev->GetImmediateContext(ctx.out());
        D3D11_TEXTURE2D_DESC have = {};
        if (staging) staging->GetDesc(&have);
        if (have.Width != d.Width || have.Height != d.Height || have.Format != d.Format) {
            D3D11_TEXTURE2D_DESC n = {};
            n.Width = d.Width;
            n.Height = d.Height;
            n.Format = d.Format;
            n.MipLevels = n.ArraySize = n.SampleDesc.Count = 1;
            n.Usage = D3D11_USAGE_STAGING;
            n.CPUAccessFlags = D3D11_CPU_ACCESS_READ;
            if (FAILED(dev->CreateTexture2D(&n, 0, staging.out()))) return false;
        }
        ctx->CopySubresourceRegion(staging.p, 0, 0, 0, 0, tex.p, slice, 0);
        return SUCCEEDED(ctx->Map(staging.p, 0, D3D11_MAP_READ, 0, &map));
    }

    // planeH: rows of brightness in memory, the color comes after them
    template <class F> void show(const uint8_t* p, int pitch, int planeH, IMFMediaType* type, bool ten, F use) {
        UINT32 w = 0, h = 0;
        MFGetAttributeSize(type, MF_MT_FRAME_SIZE, &w, &h);
        int x = 0, y = 0;
        MFVideoArea area;
        if (SUCCEEDED(type->GetBlob(MF_MT_MINIMUM_DISPLAY_APERTURE, (UINT8*)&area, sizeof area, 0)) && area.Area.cx > 0 && area.Area.cy > 0) {
            x = area.OffsetX.value & ~1;
            y = area.OffsetY.value & ~1;
            w = area.Area.cx;
            h = area.Area.cy;
        }
        int bytes = ten ? 2 : 1;
        Yuv f;
        f.w = w;
        f.h = h;
        f.pitch = pitch;
        f.y = p + (size_t)y * pitch + x * bytes;
        f.uv = p + (size_t)pitch * planeH + (size_t)(y / 2) * pitch + x * bytes;
        if (ten) {
            int wide = (f.w + 1) & ~1, colorRows = (f.h + 1) / 2;
            eight.resize((size_t)wide * (f.h + colorRows));
            upperBytes(f.y, pitch, wide, f.h, eight.data());
            upperBytes(f.uv, pitch, wide, colorRows, &eight[(size_t)wide * f.h]);
            f.y = eight.data();
            f.uv = f.y + (size_t)wide * f.h;
            f.pitch = wide;
        }
        use(f);
    }
    static void upperBytes(const uint8_t* src, int pitch, int w, int h, uint8_t* out) {
        for (int y = 0; y < h; y++, src += pitch, out += w) {
            int x = 0;
            for (; x + 16 <= w; x += 16) {
                __m128i a = _mm_srli_epi16(_mm_loadu_si128((const __m128i*)(src + x * 2)), 8);
                __m128i b = _mm_srli_epi16(_mm_loadu_si128((const __m128i*)(src + x * 2 + 16)), 8);
                _mm_storeu_si128((__m128i*)(out + x), _mm_packus_epi16(a, b));
            }
            for (; x < w; x++) out[x] = src[x * 2 + 1];
        }
    }
};

// ---------------------------------------------------------------- the video track

typedef Ref<IMFSample> Decoded;

inline const wchar_t* noPicture() { return L"Windows has no decoder for this video, so no picture. Cutting still works."; }
inline const wchar_t* cantEncode() { return 0; }        // why nothing can be encoded on this PC. Windows always can
static const wchar_t* const kDecoderName = L"Windows";

struct VideoDecoder {
    enum Step { Broken = -1, Busy, Frame, End };
    static const int64_t kFrameTime = 333333;       // made up times: decoders hand them back, so they carry a frame's place
    enum { kKeepsRange = true };                    // full range video comes out as such

    const Movie& m;
    const Track& t;
    Decoder d;
    FrameReader reader;
    bool onGpu = false;
    int next = 0;                   // decode index of the next sample to feed
    std::vector<int> place;         // decode index -> place in Track::order
    int from = 0;                   // pictures at places before this are only decoded if others need them
    int skipped = -1;               // the last place that was left out since the last seek

    VideoDecoder(const Movie& m) : m(m), t(m.vt()), place(t.samples.size()), lengthBytes(t.nalLength()) {
        for (size_t i = 0; i < t.order.size(); i++) place[t.order[i]] = (int)i;
        eachParameterSet(t, [&](const uint8_t* p, size_t n) { headers.insert(headers.end(), { 0, 0, 0, 1 }); headers.insert(headers.end(), p, p + n); });
    }

    bool open(bool useGpu) {
        GUID sub;
        if (t.isAvc()) sub = MFVideoFormat_H264;
        else if (t.isHevc()) sub = MFVideoFormat_HEVC;
        else if (t.codec == fcc("av01")) sub = MFVideoFormat_AV1;
        else if (t.codec == fcc("vp09")) sub = MFVideoFormat_VP90;
        else if (t.codec == fcc("mp4v")) sub = MFVideoFormat_MP4V;
        else return false;
        auto input = videoType(sub, t.width, t.height, 30, 1, MFVideoInterlace_MixedInterlaceOrProgressive);
        if (t.codec == fcc("mp4v") && !t.extra.empty()) input->SetBlob(MF_MT_MPEG_SEQUENCE_HEADER, t.extra.data(), (UINT32)t.extra.size());
        Ref<IMFDXGIDeviceManager> gpu;
        if (useGpu) gpu = sharedGpu();
        if (useGpu && !gpu) return false;
        onGpu = useGpu;
        next = from = 0;
        skipped = -1;
        ended = false;
        return d.open(true, input.p, gpu.p);
    }
    bool openAny() { return open(true) || open(false); }
    bool starting() const { return false; }         // going somewhere takes so long that the first picture should be waited for

    void seek(int key) { d.flush(); next = key; skipped = -1; ended = false; }
    // so that the shown frame f comes out after a few steps
    void seekFrame(int f) { from = t.firstShown + f; seek(keyFor(t, from)); }

    // one unit of work. at: the picture's place in Track::order
    Step step(Decoded& s, int& at) {
        Decoder::Result r = d.pull(s);
        if (r == Decoder::Got) {
            LONGLONG time = 0;
            s->GetSampleTime(&time);
            at = (int)((time + kFrameTime / 2) / kFrameTime);
            return Frame;
        }
        if (r == Decoder::Broken) return Broken;
        if (ended) return End;
        if (next >= (int)t.samples.size()) { d.drain(); ended = true; return Busy; }
        if (!load(next)) return Broken;
        if (place[next] < from && !needed) { skipped = std::max(skipped, place[next++]); return Busy; }
        auto packed = makeSample(packet.size(), place[next] * kFrameTime, kFrameTime, [&](BYTE* p) { memcpy(p, packet.data(), packet.size()); return true; });
        if (!packed) return Broken;
        if (t.samples[next].key) packed->SetUINT32(MFSampleExtension_CleanPoint, 1);
        r = d.feed(packed.p);
        if (r == Decoder::Broken && ++failures > 60) return Broken;
        if (r != Decoder::NeedsMore) next++;
        return Busy;
    }
    // w, h: the size after turning
    bool toScreen(const Decoded& s, int w, int h, Picture& p) { return reader.toScreen(s.p, d.type.p, w, h, turnsOf(t), p); }
    bool toEncoder(const Decoded& s, int w, int h, uint8_t* out) { return reader.toEncoder(s.p, d.type.p, w, h, turnsOf(t), out); }

    // what the decoder says about the color, or what is usual for this size if it says nothing
    Color color(const Decoded&) const {
        IMFMediaType* type = d.type.p;
        Color c;
        if (t.height < 720) c.primaries = c.matrix = 6;
        switch (MFGetAttributeUINT32(type, MF_MT_YUV_MATRIX, 0)) {
        case 0: break;
        case 1: c.matrix = 1; break;
        case 2: c.matrix = 6; break;
        case 3: c.matrix = 7; break;
        default: c.matrix = 9;
        }
        switch (MFGetAttributeUINT32(type, MF_MT_VIDEO_PRIMARIES, 0)) {
        case 2: c.primaries = 1; break;
        case 4: c.primaries = 5; break;
        case 5: c.primaries = 6; break;
        case 6: c.primaries = 7; break;
        case 9: c.primaries = 9; break;
        }
        switch (MFGetAttributeUINT32(type, MF_MT_TRANSFER_FUNCTION, 0)) {
        case 0: break;
        case 7: c.transfer = 13; break;
        case 15: c.transfer = 16; break;
        case 16: c.transfer = 18; break;
        default: c.transfer = 1;
        }
        c.full = MFGetAttributeUINT32(type, MF_MT_VIDEO_NOMINAL_RANGE, 0) == MFNominalRange_0_255;
        return c;
    }

private:
    Bytes headers, packet;
    int lengthBytes, failures = 0;
    bool ended = false, needed = true;      // needed: other pictures are built from the one in packet, or may be

    // Files have the length in front of each NAL unit, decoders want 0 0 0 1 there
    bool load(int i) {
        const Sample& s = t.samples[i];
        needed = !lengthBytes || !t.isAvc();
        size_t p = lengthBytes && s.key ? headers.size() : 0;
        packet.resize(p + s.size);
        if (p) memcpy(packet.data(), headers.data(), p);
        if (s.size && !m.file.read(s.off, &packet[p], s.size)) return false;
        if (!lengthBytes) return true;
        while (p + lengthBytes <= packet.size()) {
            size_t len = 0;
            for (int k = 0; k < lengthBytes; k++) len = len << 8 | packet[p + k];
            if (len > packet.size() - p - lengthBytes) break;
            if (lengthBytes < 4) packet.insert(packet.begin() + p, 4 - lengthBytes, 0);
            wr32(&packet[p], 1);
            if (len && packet[p + 4] & 0x60) needed = true;         // nal_ref_idc
            p += 4 + len;
        }
        packet.resize(p);
        return true;
    }
};

// ---------------------------------------------------------------- the sound track

struct AudioDecoder : SoundTrack {
    AudioDecoder(const Movie& m) : SoundTrack(m) {}

    bool open() {
        if (isRaw()) return openRaw();
        rate = t.rate ? t.rate : (int)t.timescale;
        int channels = std::max(1, t.channels);
        GUID sub;
        Bytes setup;
        bool mp4a = t.codec == fcc("mp4a");
        if (mp4a && (t.objectType == 0x40 || t.objectType == 0x67) && !t.extra.empty()) {
            readAacSetup(rate, channels);
            sub = MFAudioFormat_AAC;
            setup.assign(12, 0);            // the end of a HEAACWAVEINFO
            setup[2] = 0xFE;
            setup.insert(setup.end(), t.extra.begin(), t.extra.end());
        }
        else if (t.codec == fcc(".mp3") || (mp4a && (t.objectType == 0x6B || t.objectType == 0x69))) sub = MFAudioFormat_MP3;
        else if (t.codec == fcc("Opus")) { sub = MFAudioFormat_Opus; setup = t.extra; }
        else if (t.codec == fcc("fLaC")) { sub = MFAudioFormat_FLAC; setup = t.extra; }
        else if (t.codec == fcc("ac-3")) sub = MFAudioFormat_Dolby_AC3;
        else return false;

        auto input = audioType(sub, rate, channels);
        input->SetUINT32(MF_MT_AUDIO_BLOCK_ALIGNMENT, 1);
        if (sub == MFAudioFormat_AAC) input->SetUINT32(MF_MT_AAC_PAYLOAD_TYPE, 0);
        if (!setup.empty()) input->SetBlob(MF_MT_USER_DATA, setup.data(), (UINT32)setup.size());
        if (!d.open(false, input.p, 0)) return false;
        if (d.type) rate = MFGetAttributeUINT32(d.type.p, MF_MT_AUDIO_SAMPLES_PER_SECOND, rate);
        return true;
    }
private:
    Decoder d;

    void restart() override { d.flush(); }
    bool decodeMore() override {
        for (int guard = 0; guard < 64; guard++) {
            Ref<IMFSample> s;
            Decoder::Result r = d.pull(s);
            if (r == Decoder::Got) return take(s.p);
            if (r == Decoder::Broken || ended) return false;
            if (next >= t.samples.size()) { d.drain(); ended = true; continue; }
            if (!loadNext()) return false;
            const Sample& in = t.samples[next];
            auto packed = makeSample(bytes.size(), llround(t.sec(in.pts) * 1e7), llround(t.sec(in.dur) * 1e7), [&](BYTE* p) { memcpy(p, bytes.data(), bytes.size()); return true; });
            if (!packed) return false;
            packed->SetUINT32(MFSampleExtension_CleanPoint, 1);
            if (d.feed(packed.p) != Decoder::NeedsMore) next++;
        }
        return true;
    }
    bool take(IMFSample* s) {
        LONGLONG time = 0;
        s->GetSampleTime(&time);
        GUID sub = {};
        d.type->GetGUID(MF_MT_SUBTYPE, &sub);
        rate = MFGetAttributeUINT32(d.type.p, MF_MT_AUDIO_SAMPLES_PER_SECOND, rate);
        int channels = MFGetAttributeUINT32(d.type.p, MF_MT_AUDIO_NUM_CHANNELS, 2);
        int64_t pos = llround(time * 1e-7 * rate);
        Ref<IMFMediaBuffer> b;
        BYTE* p;
        DWORD len;
        if (FAILED(s->ConvertToContiguousBuffer(b.out())) || FAILED(b->Lock(&p, 0, &len))) return false;
        const float* f = (const float*)p;
        size_t n = len / 4;
        if (sub != MFAudioFormat_Float) {
            n = len / 2;
            work.resize(n);
            for (size_t i = 0; i < n; i++) work[i] = ((const int16_t*)p)[i] / 32768.f;
            f = work.data();
        }
        if (n) push(f, (int)n / channels, channels, pos);
        b->Unlock();
        return true;
    }
};
