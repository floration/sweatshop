// Preview only: decodes frames and sound with the decoders built into Windows (Media Foundation).
#pragma once
#include "media.h"
#include <initguid.h>
#include <d3d11.h>
#include <d3d10.h>
#include <mfapi.h>
#include <mfidl.h>
#include <mftransform.h>
#include <mferror.h>
#include <mfobjects.h>
#include <mmsystem.h>
#include <thread>
#include <mutex>
#include <condition_variable>
#include <memory>
#include <deque>

template <class T> struct Ref {
    T* p = 0;
    Ref() {}
    Ref(const Ref& o) : p(o.p) { if (p) p->AddRef(); }
    Ref& operator=(const Ref& o) { if (o.p) o.p->AddRef(); reset(); p = o.p; return *this; }
    ~Ref() { reset(); }
    void reset() { if (p) { T* q = p; p = 0; q->Release(); } }
    T** out() { reset(); return &p; }
    T* operator->() const { return p; }
    explicit operator bool() const { return p != 0; }
};

struct Decoder {
    Ref<IMFTransform> t;
    Ref<IMFMediaType> type;     // current output type
    DWORD in = 0, out = 0; bool video = false;

    bool pickOutput() {
        Ref<IMFMediaType> best; GUID want[4]; int n = 0;
        if (video) { want[n++] = MFVideoFormat_NV12; want[n++] = MFVideoFormat_P010; }
        else { want[n++] = MFAudioFormat_PCM; want[n++] = MFAudioFormat_Float; }
        for (int w = 0; w < n && !best; w++) for (DWORD i = 0;; i++) {
            Ref<IMFMediaType> c; if (FAILED(t->GetOutputAvailableType(out, i, c.out()))) break;
            GUID g; if (FAILED(c->GetGUID(MF_MT_SUBTYPE, &g)) || g != want[w]) continue;
            if (g == MFAudioFormat_PCM && MFGetAttributeUINT32(c.p, MF_MT_AUDIO_BITS_PER_SAMPLE, 16) != 16) continue;
            best = c; break;
        }
        if (!best || FAILED(t->SetOutputType(out, best.p, 0))) return false;
        type = best; return true;
    }
    bool open(bool vid, IMFMediaType* it, IUnknown* mgr) {
        video = vid; GUID sub; it->GetGUID(MF_MT_SUBTYPE, &sub);
        MFT_REGISTER_TYPE_INFO ri = { vid ? MFMediaType_Video : MFMediaType_Audio, sub };
        IMFActivate** act = 0; UINT32 n = 0;
        if (FAILED(MFTEnumEx(vid ? MFT_CATEGORY_VIDEO_DECODER : MFT_CATEGORY_AUDIO_DECODER, MFT_ENUM_FLAG_SYNCMFT | MFT_ENUM_FLAG_LOCALMFT | MFT_ENUM_FLAG_SORTANDFILTER, &ri, 0, &act, &n))) return false;
        bool ok = false;
        for (UINT32 i = 0; i < n; i++) {
            if (!ok && SUCCEEDED(act[i]->ActivateObject(__uuidof(IMFTransform), (void**)t.out()))) {
                DWORD a, b; in = out = 0; if (SUCCEEDED(t->GetStreamIDs(1, &a, 1, &b))) { in = a; out = b; }
                bool good = true;
                if (mgr) {
                    Ref<IMFAttributes> at; UINT32 aware = 0;
                    if (SUCCEEDED(t->GetAttributes(at.out())) && at) at->GetUINT32(MF_SA_D3D11_AWARE, &aware);
                    good = aware && SUCCEEDED(t->ProcessMessage(MFT_MESSAGE_SET_D3D_MANAGER, (ULONG_PTR)mgr));
                }
                ok = good && SUCCEEDED(t->SetInputType(in, it, 0));
                if (ok) { pickOutput(); t->ProcessMessage(MFT_MESSAGE_NOTIFY_BEGIN_STREAMING, 0); t->ProcessMessage(MFT_MESSAGE_NOTIFY_START_OF_STREAM, 0); }
                else t.reset();
            }
            act[i]->Release();
        }
        CoTaskMemFree(act);
        return ok;
    }
    // 1 taken, 0 full (pull first), -1 broken
    int feed(const Bytes& d, int64_t time, int64_t dur, bool key) {
        Ref<IMFMediaBuffer> b; Ref<IMFSample> s; BYTE* p;
        if (FAILED(MFCreateMemoryBuffer((DWORD)std::max<size_t>(1, d.size()), b.out())) || FAILED(MFCreateSample(s.out())) || FAILED(b->Lock(&p, 0, 0))) return -1;
        memcpy(p, d.data(), d.size()); b->Unlock(); b->SetCurrentLength((DWORD)d.size());
        s->AddBuffer(b.p); s->SetSampleTime(time); s->SetSampleDuration(dur); if (key) s->SetUINT32(MFSampleExtension_CleanPoint, 1);
        HRESULT hr = t->ProcessInput(in, s.p, 0);
        return SUCCEEDED(hr) ? 1 : hr == MF_E_NOTACCEPTING ? 0 : -1;
    }
    // 1 got one, 0 needs input, -1 broken
    int pull(Ref<IMFSample>& s) {
        for (int tries = 0; tries < 8; tries++) {
            MFT_OUTPUT_STREAM_INFO si = {}; t->GetOutputStreamInfo(out, &si);
            MFT_OUTPUT_DATA_BUFFER b = {}; b.dwStreamID = out; Ref<IMFSample> own;
            if (!(si.dwFlags & (MFT_OUTPUT_STREAM_PROVIDES_SAMPLES | MFT_OUTPUT_STREAM_CAN_PROVIDE_SAMPLES))) {
                Ref<IMFMediaBuffer> mb; MFCreateSample(own.out());
                if (FAILED(MFCreateMemoryBuffer(std::max<DWORD>(si.cbSize, 65536), mb.out()))) return -1;
                own->AddBuffer(mb.p); b.pSample = own.p;
            }
            DWORD st = 0; HRESULT hr = t->ProcessOutput(0, 1, &b, &st);
            if (b.pEvents) b.pEvents->Release();
            if (SUCCEEDED(hr) && b.pSample) { if (own) s = own; else { s.reset(); s.p = b.pSample; } return 1; }
            if (!own && b.pSample) b.pSample->Release();
            if (hr == MF_E_TRANSFORM_NEED_MORE_INPUT) return 0;
            if (hr == MF_E_TRANSFORM_STREAM_CHANGE || hr == MF_E_TRANSFORM_TYPE_NOT_SET || (b.dwStatus & MFT_OUTPUT_DATA_BUFFER_FORMAT_CHANGE)) { if (!pickOutput()) return -1; continue; }
            if (FAILED(hr)) return -1;
        }
        return -1;
    }
    void flush() { t->ProcessMessage(MFT_MESSAGE_COMMAND_FLUSH, 0); t->ProcessMessage(MFT_MESSAGE_NOTIFY_START_OF_STREAM, 0); }
    void drain() { t->ProcessMessage(MFT_MESSAGE_NOTIFY_END_OF_STREAM, 0); t->ProcessMessage(MFT_MESSAGE_COMMAND_DRAIN, 0); }
};

// ---------------------------------------------------------------- picture

struct Pic { int idx = -1, w = 0, h = 0; std::vector<uint32_t> px; };

// one axis of a smooth resize: for every output pixel a few input pixels and weights that sum to 256
struct Axis {
    std::vector<int> at; std::vector<int> w; int taps = 0;
    void make(int src, int dst) {
        double r = (double)src / dst, sup = std::max(1.0, r); taps = (int)ceil(sup * 2) + 1;
        at.assign(dst, 0); w.assign((size_t)dst * taps, 0);
        for (int i = 0; i < dst; i++) {
            double c = (i + .5) * r - .5; int a = (int)ceil(c - sup); a = std::max(0, std::min(a, std::max(0, src - taps)));
            at[i] = a; double sum = 0; std::vector<double> k(taps);
            for (int j = 0; j < taps; j++) { k[j] = a + j < src ? std::max(0.0, 1 - fabs(a + j - c) / sup) : 0; sum += k[j]; }
            if (sum <= 0) { k[0] = sum = 1; }
            int left = 256, big = 0; for (int j = 0; j < taps; j++) { int v = (int)(k[j] / sum * 256 + .5); w[(size_t)i * taps + j] = v; left -= v; if (v > w[(size_t)i * taps + big]) big = j; }
            w[(size_t)i * taps + big] += left;
        }
    }
};

inline void resizePlane(const uint8_t* s, int pitch, int step, int sw, int sh, uint8_t* d, int dw, int dh) {
    if (sw == dw && sh == dh) { for (int y = 0; y < sh; y++) { const uint8_t* r = s + (size_t)y * pitch; uint8_t* o = d + (size_t)y * dw; if (step == 1) memcpy(o, r, dw); else for (int x = 0; x < dw; x++) o[x] = r[(size_t)x * step]; } return; }
    Axis X, Y; X.make(sw, dw); Y.make(sh, dh);
    std::vector<uint8_t> tmp((size_t)dw * sh);
    for (int y = 0; y < sh; y++) {
        const uint8_t* r = s + (size_t)y * pitch; uint8_t* o = &tmp[(size_t)y * dw];
        for (int x = 0; x < dw; x++) {
            const int* w = &X.w[(size_t)x * X.taps]; const uint8_t* q = r + (size_t)X.at[x] * step; int v = 128, left = std::min(X.taps, sw - X.at[x]);
            for (int j = 0; j < left; j++) v += w[j] * q[(size_t)j * step];
            o[x] = (uint8_t)(v >> 8);
        }
    }
    std::vector<int> acc(dw);
    for (int y = 0; y < dh; y++) {
        std::fill(acc.begin(), acc.end(), 128);
        for (int j = 0; j < Y.taps; j++) { int w = Y.w[(size_t)y * Y.taps + j], sy = Y.at[y] + j; if (!w || sy >= sh) continue; const uint8_t* r = &tmp[(size_t)sy * dw]; for (int x = 0; x < dw; x++) acc[x] += w * r[x]; }
        for (int x = 0; x < dw; x++) d[(size_t)y * dw + x] = (uint8_t)(acc[x] >> 8);
    }
}

// rotation in quarter turns clockwise, from the track matrix
inline int turns(const Track& t) {
    int a = (int)rd32(t.matrix), b = (int)rd32(t.matrix + 4);
    return b > 0x8000 ? 1 : b < -0x8000 ? 3 : a < -0x8000 ? 2 : 0;
}
// shown size, with pixel aspect and rotation applied
inline void shownSize(const Track& t, double& w, double& h) {
    w = t.w1616 / 65536.0; h = t.h1616 / 65536.0;
    if (w < 1 || h < 1) { w = std::max(1, t.width); h = std::max(1, t.height); }
    if (turns(t) & 1) std::swap(w, h);
}

// a decoded frame, opened for reading: 8 bits a value, bp bytes apart (10-bit frames give their upper byte)
struct Planes {
    Ref<IMFMediaBuffer> mb; Ref<IMF2DBuffer> b2; bool two = false, locked = false; const uint8_t* y = 0, * uv = 0; int pitch = 0, bp = 1, w = 0, h = 0;
    ~Planes() { if (locked) { if (two) b2->Unlock2D(); else mb->Unlock(); } }
    bool lock(IMFSample* s, IMFMediaType* mt);
};
inline bool Planes::lock(IMFSample* s, IMFMediaType* mt) {
    if (FAILED(s->GetBufferByIndex(0, mb.out()))) return false;
    GUID g; mt->GetGUID(MF_MT_SUBTYPE, &g); bool ten = g == MFVideoFormat_P010;
    UINT32 cw = 0, ch = 0; MFGetAttributeSize(mt, MF_MT_FRAME_SIZE, &cw, &ch);
    int planeH = ch, ox = 0, oy = 0; w = cw; h = ch;
    MFVideoArea ar; if (SUCCEEDED(mt->GetBlob(MF_MT_MINIMUM_DISPLAY_APERTURE, (UINT8*)&ar, sizeof ar, 0)) && ar.Area.cx > 0 && ar.Area.cy > 0) { ox = ar.OffsetX.value & ~1; oy = ar.OffsetY.value & ~1; w = ar.Area.cx; h = ar.Area.cy; }
    Ref<IMFDXGIBuffer> dx; if (SUCCEEDED(mb->QueryInterface(__uuidof(IMFDXGIBuffer), (void**)dx.out()))) {
        Ref<ID3D11Texture2D> tx; if (SUCCEEDED(dx->GetResource(__uuidof(ID3D11Texture2D), (void**)tx.out()))) { D3D11_TEXTURE2D_DESC d; tx->GetDesc(&d); planeH = d.Height; }
    }
    BYTE* p = 0; LONG pt = 0; two = SUCCEEDED(mb->QueryInterface(__uuidof(IMF2DBuffer), (void**)b2.out())) && SUCCEEDED(b2->Lock2D(&p, &pt));
    if (!two) { DWORD len = 0; if (FAILED(mb->Lock(&p, 0, &len))) return false; pt = MFGetAttributeUINT32(mt, MF_MT_DEFAULT_STRIDE, cw * (ten ? 2 : 1)); if (len < (DWORD)pt * planeH * 3 / 2) { mb->Unlock(); return false; } }
    locked = true; pitch = pt; bp = ten ? 2 : 1; int hi = ten ? 1 : 0;
    y = p + (size_t)oy * pitch + ox * bp + hi;
    uv = p + (size_t)pitch * planeH + (size_t)(oy / 2) * pitch + ox * bp + hi;
    return true;
}

// for the encoder: resized and upright, still in the source's own colours
inline bool sampleNV12(IMFSample* s, IMFMediaType* mt, int outW, int outH, int turn, std::vector<uint8_t>& nv) {
    Planes q; if (!q.lock(s, mt)) return false;
    nv.resize((size_t)outW * outH * 3 / 2); int bw = turn & 1 ? outH : outW, bh = turn & 1 ? outW : outH;
    std::vector<uint8_t> P[3];
    auto put = [&](const std::vector<uint8_t>& a, int w, int h, uint8_t* d, int step) {     // w, h: before turning
        int W = turn & 1 ? h : w, H = turn & 1 ? w : h;
        for (int y = 0; y < h; y++) for (int x = 0; x < w; x++) {
            int X = x, Z = y; if (turn == 1) { X = W - 1 - y; Z = x; } else if (turn == 2) { X = W - 1 - x; Z = H - 1 - y; } else if (turn == 3) { X = y; Z = H - 1 - x; }
            d[(size_t)Z * outW + (size_t)X * step] = a[(size_t)y * w + x];
        }
    };
    if (!turn) resizePlane(q.y, q.pitch, q.bp, q.w, q.h, nv.data(), bw, bh);
    else { P[0].resize((size_t)bw * bh); resizePlane(q.y, q.pitch, q.bp, q.w, q.h, P[0].data(), bw, bh); put(P[0], bw, bh, nv.data(), 1); }
    for (int c = 1; c < 3; c++) { P[c].resize((size_t)(bw / 2) * (bh / 2)); resizePlane(q.uv + (c - 1) * q.bp, q.pitch, 2 * q.bp, (q.w + 1) / 2, (q.h + 1) / 2, P[c].data(), bw / 2, bh / 2); put(P[c], bw / 2, bh / 2, nv.data() + (size_t)outW * outH + c - 1, 2); }
    return true;
}

inline bool samplePic(IMFSample* s, IMFMediaType* mt, int outW, int outH, int turn, Pic& pic) {
    int bw = turn & 1 ? outH : outW, bh = turn & 1 ? outW : outH, h;
    std::vector<uint8_t> Y((size_t)bw * bh), U(Y.size()), V(Y.size());
    {
        Planes q; if (!q.lock(s, mt)) return false; h = q.h;
        resizePlane(q.y, q.pitch, q.bp, q.w, q.h, Y.data(), bw, bh);
        resizePlane(q.uv, q.pitch, 2 * q.bp, (q.w + 1) / 2, (q.h + 1) / 2, U.data(), bw, bh);
        resizePlane(q.uv + q.bp, q.pitch, 2 * q.bp, (q.w + 1) / 2, (q.h + 1) / 2, V.data(), bw, bh);
    }
    UINT32 mat = MFGetAttributeUINT32(mt, MF_MT_YUV_MATRIX, 0); bool full = MFGetAttributeUINT32(mt, MF_MT_VIDEO_NOMINAL_RANGE, 0) == MFNominalRange_0_255;
    double kr = .2126, kb = .0722; if (mat == MFVideoTransferMatrix_BT601 || (!mat && h < 720)) { kr = .299; kb = .114; } else if (mat == 4 || mat == 5) { kr = .2627; kb = .0593; }
    double ys = full ? 1 : 255.0 / 219, cs = full ? 1 : 255.0 / 224; int yo = full ? 0 : 16;
    int cy = (int)(ys * 65536), rv = (int)(2 * (1 - kr) * cs * 65536), bu = (int)(2 * (1 - kb) * cs * 65536), gu = (int)(2 * (1 - kb) * kb / (1 - kr - kb) * cs * 65536), gv = (int)(2 * (1 - kr) * kr / (1 - kr - kb) * cs * 65536);
    pic.w = outW; pic.h = outH; pic.px.resize((size_t)outW * outH);
    auto cl = [](int v) { v >>= 16; return (uint32_t)(v < 0 ? 0 : v > 255 ? 255 : v); };
    for (int y = 0; y < bh; y++) for (int x = 0; x < bw; x++) {
        size_t i = (size_t)y * bw + x; int l = (Y[i] - yo) * cy + 32768, u = U[i] - 128, v = V[i] - 128;
        uint32_t c = cl(l + rv * v) << 16 | cl(l - gu * u - gv * v) << 8 | cl(l + bu * u);
        int X = x, Z = y; if (turn == 1) { X = outW - 1 - y; Z = x; } else if (turn == 2) { X = outW - 1 - x; Z = outH - 1 - y; } else if (turn == 3) { X = y; Z = outH - 1 - x; }
        pic.px[(size_t)Z * outW + X] = c;
    }
    return true;
}

struct Gpu {
    Ref<ID3D11Device> dev; Ref<IMFDXGIDeviceManager> mgr;
    bool open() {
        D3D_FEATURE_LEVEL fl[] = { D3D_FEATURE_LEVEL_11_1, D3D_FEATURE_LEVEL_11_0, D3D_FEATURE_LEVEL_10_1, D3D_FEATURE_LEVEL_10_0 };
        if (FAILED(D3D11CreateDevice(0, D3D_DRIVER_TYPE_HARDWARE, 0, D3D11_CREATE_DEVICE_VIDEO_SUPPORT, fl, 4, D3D11_SDK_VERSION, dev.out(), 0, 0))) return false;
        Ref<ID3D10Multithread> mt; if (SUCCEEDED(dev->QueryInterface(__uuidof(ID3D10Multithread), (void**)mt.out()))) mt->SetMultithreadProtected(TRUE);
        UINT tok; return SUCCEEDED(MFCreateDXGIDeviceManager(&tok, mgr.out())) && SUCCEEDED(mgr->ResetDevice(dev.p, tok));
    }
};

struct VideoDec {
    const Movie& m; const Track& t; Gpu gpu; Decoder d; bool open_ = false, hw = false;
    Bytes params; int nal = 0; std::vector<int> rank;       // rank: decode index -> place in presentation order
    int next = 0; bool ended = false; int failures = 0;
    VideoDec(const Movie& m) : m(m), t(m.vt()) {
        rank.resize(t.s.size()); for (size_t i = 0; i < t.ord.size(); i++) rank[t.ord[i]] = (int)i;
        const Bytes& e = t.extra; auto add = [&](const uint8_t* p, size_t n) { params.insert(params.end(), { 0, 0, 0, 1 }); params.insert(params.end(), p, p + n); };
        if (isAvc() && e.size() > 6) {
            nal = (e[4] & 3) + 1; size_t p = 5;
            for (int k = 0; k < 2 && p < e.size(); k++) { int n = e[p++] & (k ? 255 : 31); while (n-- && p + 2 <= e.size()) { size_t l = rd16(&e[p]); p += 2; if (p + l > e.size()) break; add(&e[p], l); p += l; } }
        }
        if (isHevc() && e.size() > 22) {
            nal = (e[21] & 3) + 1; size_t p = 23; int a = e[22];
            while (a-- && p + 3 <= e.size()) { int n = rd16(&e[p + 1]); p += 3; while (n-- && p + 2 <= e.size()) { size_t l = rd16(&e[p]); p += 2; if (p + l > e.size()) return; add(&e[p], l); p += l; } }
        }
    }
    bool isAvc() const { return t.codec == fcc("avc1") || t.codec == fcc("avc3"); }
    bool isHevc() const { return t.codec == fcc("hvc1") || t.codec == fcc("hev1") || t.codec == fcc("dvh1") || t.codec == fcc("dvhe"); }
    bool open(bool useGpu) {
        GUID g = isAvc() ? MFVideoFormat_H264 : isHevc() ? MFVideoFormat_HEVC : t.codec == fcc("av01") ? MFVideoFormat_AV1 : t.codec == fcc("vp09") ? MFVideoFormat_VP90 : t.codec == fcc("mp4v") ? MFVideoFormat_MP4V : GUID{};
        if (g == GUID{}) return false;
        Ref<IMFMediaType> it; MFCreateMediaType(it.out()); it->SetGUID(MF_MT_MAJOR_TYPE, MFMediaType_Video); it->SetGUID(MF_MT_SUBTYPE, g);
        MFSetAttributeSize(it.p, MF_MT_FRAME_SIZE, t.width, t.height); MFSetAttributeRatio(it.p, MF_MT_FRAME_RATE, 30, 1); MFSetAttributeRatio(it.p, MF_MT_PIXEL_ASPECT_RATIO, 1, 1);
        it->SetUINT32(MF_MT_INTERLACE_MODE, MFVideoInterlace_MixedInterlaceOrProgressive);
        if (g == MFVideoFormat_MP4V && !t.extra.empty()) it->SetBlob(MF_MT_MPEG_SEQUENCE_HEADER, t.extra.data(), (UINT32)t.extra.size());
        hw = useGpu && (gpu.mgr || gpu.open());
        if (useGpu && !hw) return false;
        next = 0; ended = false;
        return open_ = d.open(true, it.p, hw ? (IUnknown*)gpu.mgr.p : 0);
    }
    bool openAny() { return open(true) || open(false); }
    void seek(int key) { d.flush(); next = key; ended = false; }
    bool packet(int i, Bytes& o) {
        const Sample& s = t.s[i]; Bytes b(s.size); o.clear();
        if (s.size && !m.f.read(s.off, b.data(), b.size())) return false;
        if (!nal) { o.swap(b); return true; }
        if (s.key) o = params;
        size_t p = 0;
        while (p + nal <= b.size()) { size_t l = 0; for (int k = 0; k < nal; k++) l = l << 8 | b[p + k]; p += nal; if (l > b.size() - p) break; o.insert(o.end(), { 0, 0, 0, 1 }); o.insert(o.end(), &b[0] + p, &b[0] + p + l); p += l; }
        return true;
    }
    // one unit of work: 1 = picture in s with presentation rank r, 0 = keep going, 2 = nothing left, -1 = broken
    int step(Ref<IMFSample>& s, int& r) {
        int g = d.pull(s);
        if (g == 1) { LONGLONG tm = 0; s->GetSampleTime(&tm); r = (int)((tm + 166666) / 333333); return 1; }
        if (g < 0) return -1;
        if (ended) return 2;
        if (next >= (int)t.s.size()) { d.drain(); ended = true; return 0; }
        Bytes b; if (!packet(next, b)) return -1;
        int f = d.feed(b, (int64_t)rank[next] * 333333, 333333, t.s[next].key);
        if (f < 0) { failures++; next++; return failures > 60 ? -1 : 0; }
        if (f > 0) next++;
        return 0;
    }
};

// ---------------------------------------------------------------- sound

struct AudioDec {
    const Movie& m; const Track& t; Decoder d; bool pcm = false; int rate = 0, ch = 0; size_t next = 0; bool ended = false;
    std::vector<float> fifo; int64_t at = 0;    // fifo is stereo, at = position of its first frame, in output samples
    AudioDec(const Movie& m) : m(m), t(m.tracks[m.a]) {}
    bool open() {
        uint32_t c = t.codec; GUID g = {};
        rate = t.rate ? t.rate : (int)t.ts; ch = std::max(1, t.channels);
        if (t.bpp && (c == fcc("sowt") || c == fcc("twos") || c == fcc("lpcm") || c == fcc("ipcm") || c == fcc("fpcm") || c == fcc("in24") || c == fcc("in32") || c == fcc("fl32")) && (t.bits == 16 || t.bits == 24 || t.bits == 32)) { rate = t.ts; return pcm = true; }
        Bytes ud;
        if (c == fcc("mp4a") && (t.oti == 0x40 || t.oti == 0x67) && !t.extra.empty()) {
            static const int fr[] = { 96000,88200,64000,48000,44100,32000,24000,22050,16000,12000,11025,8000,7350 };
            if (t.extra.size() > 1) { int x = (t.extra[0] & 7) << 1 | t.extra[1] >> 7, n = t.extra[1] >> 3 & 15; if (x < 13) rate = fr[x]; if (n && n < 8) ch = n == 7 ? 8 : n; }
            g = MFAudioFormat_AAC; ud.assign(12, 0); ud[2] = 0xFE; ud.insert(ud.end(), t.extra.begin(), t.extra.end());
        }
        else if (c == fcc(".mp3") || (c == fcc("mp4a") && (t.oti == 0x6B || t.oti == 0x69))) g = MFAudioFormat_MP3;
        else if (c == fcc("Opus")) { g = MFAudioFormat_Opus; ud = t.extra; }
        else if (c == fcc("fLaC")) { g = MFAudioFormat_FLAC; ud = t.extra; }
        else if (c == fcc("ac-3")) g = MFAudioFormat_Dolby_AC3;
        else return false;
        Ref<IMFMediaType> it; MFCreateMediaType(it.out()); it->SetGUID(MF_MT_MAJOR_TYPE, MFMediaType_Audio); it->SetGUID(MF_MT_SUBTYPE, g);
        it->SetUINT32(MF_MT_AUDIO_SAMPLES_PER_SECOND, rate); it->SetUINT32(MF_MT_AUDIO_NUM_CHANNELS, ch); it->SetUINT32(MF_MT_AUDIO_BITS_PER_SAMPLE, 16); it->SetUINT32(MF_MT_AUDIO_BLOCK_ALIGNMENT, 1);
        if (g == MFAudioFormat_AAC) it->SetUINT32(MF_MT_AAC_PAYLOAD_TYPE, 0);
        if (!ud.empty()) it->SetBlob(MF_MT_USER_DATA, ud.data(), (UINT32)ud.size());
        if (!d.open(false, it.p, 0)) return false;
        if (d.type) rate = MFGetAttributeUINT32(d.type.p, MF_MT_AUDIO_SAMPLES_PER_SECOND, rate);
        return true;
    }
    void seek(double sec) {
        fifo.clear(); ended = false; int64_t p = llround((sec - 0.1) * t.ts);
        size_t lo = 0, hi = t.s.size(); while (lo < hi) { size_t k = (lo + hi) / 2; if (t.s[k].pts + t.s[k].dur <= p) lo = k + 1; else hi = k; }
        next = lo; if (!pcm) d.flush();
    }
    void push(const float* f, int n, int c, int64_t pos) {
        if (fifo.empty()) at = pos;
        int64_t end = at + (int64_t)fifo.size() / 2;
        if (pos > end + rate / 100) fifo.insert(fifo.end(), (size_t)std::min<int64_t>(pos - end, rate * 60ll) * 2, 0.f);
        for (int i = 0; i < n; i++, f += c) {
            float l = f[0], r = c > 1 ? f[1] : f[0];
            if (c >= 5) { l = (l + .7f * f[2] + .7f * f[c - 2]) * .5f; r = (r + .7f * f[2] + .7f * f[c - 1]) * .5f; }
            fifo.push_back(l); fifo.push_back(r);
        }
    }
    bool more() {
        if (pcm) {
            if (next >= t.s.size()) return false;
            const Sample& s = t.s[next++]; Bytes b(s.size); if (!m.f.read(s.off, b.data(), b.size())) return false;
            int by = t.bits / 8, c = std::max(1, (int)(t.bpp / by)), n = s.size / (by * c); std::vector<float> f((size_t)n * c); bool le = t.pcmFlags & 1;
            for (size_t i = 0; i < f.size(); i++) { uint32_t v = 0; for (int k = 0; k < by; k++) v = v << 8 | b[i * by + (le ? by - 1 - k : k)]; v <<= 32 - t.bits; if (t.pcmFlags & 2) memcpy(&f[i], &v, 4); else f[i] = (int32_t)v / 2147483648.f; }
            push(f.data(), n, c, s.pts); return true;
        }
        for (int guard = 0; guard < 64; guard++) {
            Ref<IMFSample> s; int g = d.pull(s);
            if (g == 1) {
                LONGLONG tm = 0; s->GetSampleTime(&tm); GUID sub = {}; d.type->GetGUID(MF_MT_SUBTYPE, &sub);
                rate = MFGetAttributeUINT32(d.type.p, MF_MT_AUDIO_SAMPLES_PER_SECOND, rate); int c = MFGetAttributeUINT32(d.type.p, MF_MT_AUDIO_NUM_CHANNELS, 2);
                Ref<IMFMediaBuffer> b; if (FAILED(s->ConvertToContiguousBuffer(b.out()))) return false;
                BYTE* p; DWORD len; if (FAILED(b->Lock(&p, 0, &len))) return false;
                int64_t pos = llround(tm * 1e-7 * rate);
                if (sub == MFAudioFormat_Float) push((float*)p, len / 4 / c, c, pos);
                else { std::vector<float> f(len / 2); for (size_t i = 0; i < f.size(); i++) f[i] = ((int16_t*)p)[i] / 32768.f; push(f.data(), (int)f.size() / c, c, pos); }
                b->Unlock(); return true;
            }
            if (g < 0 || ended) return false;
            if (next >= t.s.size()) { d.drain(); ended = true; continue; }
            const Sample& s2 = t.s[next]; Bytes b(s2.size); if (!m.f.read(s2.off, b.data(), b.size())) return false;
            if (d.feed(b, llround(t.sec(s2.pts) * 1e7), llround(t.sec(s2.dur) * 1e7), true)) next++;
        }
        return true;
    }
    // stereo samples from position pos on, silence where there is no sound
    void read(int64_t pos, int n, float* o) {
        while (at + (int64_t)fifo.size() / 2 < pos + n || fifo.empty()) {
            if (!fifo.empty() && at < pos) { size_t cut = (size_t)std::min<int64_t>(pos - at, fifo.size() / 2); fifo.erase(fifo.begin(), fifo.begin() + cut * 2); at += cut; }
            if (!more()) break;
        }
        for (int i = 0; i < n; i++) { int64_t k = pos + i - at; bool in = k >= 0 && k < (int64_t)fifo.size() / 2; o[i * 2] = in ? fifo[k * 2] : 0; o[i * 2 + 1] = in ? fifo[k * 2 + 1] : 0; }
    }
};

// ---------------------------------------------------------------- player

struct Player {
    std::shared_ptr<Movie> m; HWND wnd; bool mute;
    std::thread vth, ath; std::mutex mu; std::condition_variable cv; bool quit = false;
    int target = 0, viewW = 0, viewH = 0; std::shared_ptr<Pic> shown; bool dead = false, silent = false, hw = false;
    std::deque<std::shared_ptr<Pic>> cache;
    // playback clock
    std::atomic<bool> playing{ false }; double from = 0, until = 0; LARGE_INTEGER q0; std::atomic<int64_t> heard{ -1 }; std::atomic<int> heardRate{ 48000 }; std::atomic<bool> stopAudio{ false };

    Player(std::shared_ptr<Movie> mv, HWND w, bool mute) : m(mv), wnd(w), mute(mute) { vth = std::thread([this] { video(); }); }
    ~Player() { stop(); { std::lock_guard<std::mutex> l(mu); quit = true; } cv.notify_all(); vth.join(); }

    void show(int f) { { std::lock_guard<std::mutex> l(mu); target = f; } cv.notify_all(); }
    void view(int w, int h) { { std::lock_guard<std::mutex> l(mu); if (w == viewW && h == viewH) return; viewW = w; viewH = h; cache.clear(); } cv.notify_all(); }
    std::shared_ptr<Pic> pic() { std::lock_guard<std::mutex> l(mu); return shown; }

    void publish(std::shared_ptr<Pic> p) { { std::lock_guard<std::mutex> l(mu); shown = p; } PostMessageW(wnd, WM_APP + 1, 0, 0); }

    void video() {
        CoInitializeEx(0, COINIT_MULTITHREADED);
        {
            VideoDec d(*m); bool ok = d.openAny(); hw = d.hw; int base = m->vt().vis0;
            Ref<IMFSample> held; int heldRank = -1, last = -1, prev = -1, back = 0; DWORD lastPub = 0; bool produced = false;
            auto make = [&](IMFSample* s, int rank, int w, int h) { auto p = std::make_shared<Pic>(); p->idx = rank - base; return samplePic(s, d.d.type.p, w, h, turns(m->vt()), *p) ? p : std::shared_ptr<Pic>(); };
            auto keep = [&](std::shared_ptr<Pic> p) { std::lock_guard<std::mutex> l(mu); if (p->w != viewW || p->h != viewH) return; cache.push_back(p); size_t lim = std::max<size_t>(4, (size_t)160000000 / (p->px.size() * 4 + 1)); while (cache.size() > lim) cache.pop_front(); };
            while (true) {
                int want, w, h; std::shared_ptr<Pic> hit;
                {
                    std::unique_lock<std::mutex> l(mu);
                    cv.wait(l, [&] { return quit || (ok && viewW > 0 && viewH > 0 && (!shown || shown->idx != target || shown->w != viewW || shown->h != viewH)); });
                    if (quit) break;
                    want = target; w = viewW; h = viewH;
                    for (auto& c : cache) if (c->idx == want && c->w == w && c->h == h) hit = c;
                }
                if (want != prev) { back = want < prev && prev - want <= 2 ? 16 : 0; prev = want; }
                if (hit) { publish(hit); continue; }
                int wr = want + base;
                if (heldRank == wr && held) { auto p = make(held.p, wr, w, h); if (p) { keep(p); publish(p); continue; } }
                int start = back ? std::max(0, wr - back) : wr, key = keyFor(m->vt(), start);
                // go back to a key frame unless simply decoding on gets there
                if (last >= wr || key > d.next) { d.seek(key); last = -1; held.reset(); heldRank = -1; }
                Ref<IMFSample> s; int r = 0, g = d.step(s, r);
                if (g == 1) {
                    produced = true; held = s; heldRank = r; last = r;
                    if (r == wr) { auto p = make(s.p, r, w, h); if (p) { keep(p); publish(p); } else ok = false; }
                    else if (r > wr) { auto p = make(s.p, r, w, h); if (p) { p->idx = want; keep(p); publish(p); } else ok = false; }   // the decoder skipped it
                    else if (back && r >= start) { auto p = make(s.p, r, w, h); if (p) keep(p); }
                    else if (GetTickCount() - lastPub > 60) { bool near_; { std::lock_guard<std::mutex> l(mu); near_ = target != want || playing; } if (near_ && r >= base) { auto p = make(s.p, r, w, h); if (p) publish(p); lastPub = GetTickCount(); } }
                } else if (g == 2) {
                    if (held) { auto p = make(held.p, heldRank, w, h); if (p) { p->idx = want; keep(p); publish(p); } else ok = false; } else ok = false;
                } else if (g < 0) ok = false;
                if (!ok && !produced && d.hw) { held.reset(); ok = d.open(false); hw = false; last = -1; heldRank = -1; }
                if (!ok) { dead = true; PostMessageW(wnd, WM_APP + 1, 0, 0); }
            }
            if (!ok) dead = true;
        }
        CoUninitialize();
    }

    double now() {
        if (heard >= 0) return from + (double)heard / heardRate;
        LARGE_INTEGER q, f; QueryPerformanceCounter(&q); QueryPerformanceFrequency(&f); return from + (double)(q.QuadPart - q0.QuadPart) / f.QuadPart;
    }
    void play(double a, double b) {
        stop(); from = a; until = b; heard = -1; stopAudio = false; QueryPerformanceCounter(&q0); playing = true;
        if (m->a >= 0 && !mute) { heard = 0; ath = std::thread([this] { audio(); }); }
    }
    void stop() { playing = false; stopAudio = true; if (ath.joinable()) ath.join(); }

    void audio() {
        CoInitializeEx(0, COINIT_MULTITHREADED);
        {
            AudioDec d(*m); HWAVEOUT wo = 0; bool ok = d.open();
            if (ok) { d.seek(from); std::vector<float> f(2); d.read(llround(from * d.rate), 1, f.data()); }
            WAVEFORMATEX wf = { WAVE_FORMAT_PCM, 2, (DWORD)d.rate, (DWORD)d.rate * 4, 4, 16, 0 };
            HANDLE ev = CreateEventW(0, 0, 0, 0);
            if (ok) ok = waveOutOpen(&wo, WAVE_MAPPER, &wf, (DWORD_PTR)ev, 0, CALLBACK_EVENT) == MMSYSERR_NOERROR;
            if (!ok) { silent = true; QueryPerformanceCounter(&q0); heard = -1; }
            else {
                heardRate = d.rate; const int N = d.rate / 25, K = 5; std::vector<int16_t> pcm((size_t)N * 2 * K); std::vector<float> f((size_t)N * 2); WAVEHDR hd[K] = {};
                int64_t pos = llround(from * d.rate), end = llround(until * d.rate);
                for (int i = 0; i < K; i++) { hd[i].lpData = (LPSTR)&pcm[(size_t)i * N * 2]; hd[i].dwBufferLength = N * 4; waveOutPrepareHeader(wo, &hd[i], sizeof hd[i]); hd[i].dwFlags |= WHDR_DONE; }
                while (!stopAudio) {
                    for (int i = 0; i < K && !stopAudio; i++) if (hd[i].dwFlags & WHDR_DONE) {
                        d.read(pos, N, f.data()); int16_t* o = (int16_t*)hd[i].lpData;
                        for (int k = 0; k < N * 2; k++) { float v = pos + k / 2 < end ? f[k] : 0; o[k] = (int16_t)(std::max(-1.f, std::min(1.f, v)) * 32767); }
                        pos += N; hd[i].dwFlags &= ~WHDR_DONE; waveOutWrite(wo, &hd[i], sizeof hd[i]);
                    }
                    MMTIME mt; mt.wType = TIME_SAMPLES; if (waveOutGetPosition(wo, &mt, sizeof mt) == MMSYSERR_NOERROR) { if (mt.wType == TIME_SAMPLES) heard = mt.u.sample; else if (mt.wType == TIME_BYTES) heard = mt.u.cb / 4; }
                    WaitForSingleObject(ev, 5);
                }
                waveOutReset(wo); for (auto& x : hd) waveOutUnprepareHeader(wo, &x, sizeof x); waveOutClose(wo);
            }
            CloseHandle(ev);
        }
        CoUninitialize();
    }
};
