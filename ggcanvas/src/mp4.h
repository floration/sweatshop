// mp4.h - writes an MP4 (H.264, 30 frames a second) with the encoder that is part of Windows, and reads one back for the tests.
// The system's own DLLs are loaded when they are needed: some editions of Windows come without them.
#pragma once
#include "base.h"
#include <initguid.h>
#include <mfapi.h>
#include <mfidl.h>
#include <mfreadwrite.h>
#include <codecapi.h>

struct Media {
    HRESULT(WINAPI* Startup)(ULONG, DWORD) = 0; HRESULT(WINAPI* Shutdown)() = 0; HRESULT(WINAPI* CreateMediaType)(IMFMediaType**) = 0; HRESULT(WINAPI* CreateSample)(IMFSample**) = 0; HRESULT(WINAPI* CreateMemoryBuffer)(DWORD, IMFMediaBuffer**) = 0; HRESULT(WINAPI* CreateAttributes)(IMFAttributes**, UINT32) = 0;
    HRESULT(WINAPI* CreateSink)(LPCWSTR, IMFByteStream*, IMFAttributes*, IMFSinkWriter**) = 0; HRESULT(WINAPI* CreateSource)(LPCWSTR, IMFAttributes*, IMFSourceReader**) = 0; HRESULT(WINAPI* CoInit)(LPVOID, DWORD) = 0; void(WINAPI* CoUninit)() = 0; bool ok = false;
    Media() {
        HMODULE p = LoadLibraryA("mfplat.dll"), r = LoadLibraryA("mfreadwrite.dll"), o = LoadLibraryA("ole32.dll"); if (!p || !r || !o) return; auto get = [](HMODULE m, const char* n, auto& f) { f = (typename std::remove_reference<decltype(f)>::type)(void*)GetProcAddress(m, n); return f != 0; };
        ok = get(p, "MFStartup", Startup) && get(p, "MFShutdown", Shutdown) && get(p, "MFCreateMediaType", CreateMediaType) && get(p, "MFCreateSample", CreateSample) && get(p, "MFCreateMemoryBuffer", CreateMemoryBuffer) && get(p, "MFCreateAttributes", CreateAttributes) && get(r, "MFCreateSinkWriterFromURL", CreateSink) && get(r, "MFCreateSourceReaderFromURL", CreateSource) && get(o, "CoInitializeEx", CoInit) && get(o, "CoUninitialize", CoUninit);
    }
    static Media& get() { static Media m; return m; }
    static std::wstring wide(const char* s) { wchar_t w[MAX_PATH * 2] = L""; MultiByteToWideChar(CP_ACP, 0, s, -1, w, MAX_PATH * 2); return w; }
    // On for as long as one of these exists
    struct On { bool com = false, mf = false; On() { Media& m = get(); if (!m.ok) return; com = SUCCEEDED(m.CoInit(0, COINIT_APARTMENTTHREADED)); mf = SUCCEEDED(m.Startup(MF_VERSION, MFSTARTUP_LITE)); } ~On() { Media& m = get(); if (mf) m.Shutdown(); if (com) m.CoUninit(); } };
};
template <class T> static void letGo(T*& p) { if (p) p->Release(); p = 0; }

struct Mp4Out {
    static const int FPS = 30; Media::On sys; std::string path, tmp; IMFSinkWriter* out = 0; DWORD stream = 0; int w, h; long long n = 0; bool ok = false; HRESULT why = S_OK;
    bool did(HRESULT r) { if (FAILED(r) && SUCCEEDED(why)) why = r; return SUCCEEDED(r); }
    // Until it is complete it has another name, so a video that was there before survives when something goes wrong
    Mp4Out(const char* p, int w_, int h_) : path(p), tmp(path + ".tmp"), w(w_), h(h_) {
        Media& m = Media::get(); if (!sys.mf || w < 64 || h < 64 || (w | h) & 1) { why = E_NOTIMPL; return; } IMFAttributes* a = 0; IMFMediaType *to = 0, *from = 0;
        auto type = [&](IMFMediaType*& t, const GUID& f) { return did(m.CreateMediaType(&t)) && did(t->SetGUID(MF_MT_MAJOR_TYPE, MFMediaType_Video)) && did(t->SetGUID(MF_MT_SUBTYPE, f)) && did(t->SetUINT64(MF_MT_FRAME_SIZE, (u64)w << 32 | (u32)h)) && did(t->SetUINT64(MF_MT_FRAME_RATE, (u64)FPS << 32 | 1)) && did(t->SetUINT64(MF_MT_PIXEL_ASPECT_RATIO, 1ull << 32 | 1)) && did(t->SetUINT32(MF_MT_INTERLACE_MODE, MFVideoInterlace_Progressive))
            && did(t->SetUINT32(MF_MT_YUV_MATRIX, MFVideoTransferMatrix_BT709)) && did(t->SetUINT32(MF_MT_VIDEO_PRIMARIES, MFVideoPrimaries_BT709)) && did(t->SetUINT32(MF_MT_TRANSFER_FUNCTION, MFVideoTransFunc_709)) && did(t->SetUINT32(MF_MT_VIDEO_NOMINAL_RANGE, MFNominalRange_16_235)); };
        const double mp = 1e-6 * w * h; bool good = did(m.CreateAttributes(&a, 2)) && did(a->SetGUID(MF_TRANSCODE_CONTAINERTYPE, MFTranscodeContainerType_MPEG4)) && did(m.CreateSink(Media::wide(tmp.c_str()).c_str(), 0, a, &out)) && type(to, MFVideoFormat_H264) && did(to->SetUINT32(MF_MT_AVG_BITRATE, (UINT32)(6e6 * mp + 3e6))) && did(to->SetUINT32(MF_MT_MPEG2_PROFILE, eAVEncH264VProfile_High)) && did(out->AddStream(to, &stream)) && type(from, MFVideoFormat_NV12);
        letGo(a);
        // Most of the canvas stands still most of the time, so a fixed quality makes far smaller files than a fixed rate. Encoders
        // that do not know it get the rate.
        if (good) { good = SUCCEEDED(m.CreateAttributes(&a, 2)) && SUCCEEDED(a->SetUINT32(CODECAPI_AVEncCommonRateControlMode, eAVEncCommonRateControlMode_Quality)) && SUCCEEDED(a->SetUINT32(CODECAPI_AVEncCommonQuality, 72)) && SUCCEEDED(out->SetInputMediaType(stream, from, a)); if (!good) good = did(out->SetInputMediaType(stream, from, 0)); }
        ok = good && did(out->BeginWriting()); letGo(a); letGo(to); letGo(from); if (!ok) drop();
    }
    void drop() { letGo(out); ok = false; DeleteFileA(tmp.c_str()); }
    ~Mp4Out() { if (out) drop(); } Mp4Out(const Mp4Out&) = delete; Mp4Out& operator=(const Mp4Out&) = delete;
    // px: 4 bytes a pixel. Brightness for every one, color for every four, as video wants it.
    bool frame(const u8* px) {
        if (!ok) return false; Media& m = Media::get(); const DWORD size = (DWORD)w * h * 3 / 2; IMFMediaBuffer* b = 0; IMFSample* s = 0; BYTE* d = 0; bool good = did(m.CreateMemoryBuffer(size, &b)) && did(b->Lock(&d, 0, 0));
        if (good) {
            parFor(h / 2, [&](int j) { const u8* p[2] = { px + (size_t)j * 2 * w * 4, px + (size_t)(j * 2 + 1) * w * 4 }; u8 *y[2] = { d + (size_t)j * 2 * w, d + (size_t)(j * 2 + 1) * w }, *c = d + (size_t)w * h + (size_t)j * w; for (int x = 0; x < w; x += 2) { int t[3] = {}; for (int k = 0; k < 4; k++) { const u8* q = p[k >> 1] + (x + (k & 1)) * 4; y[k >> 1][x + (k & 1)] = (u8)((11966 * q[0] + 40254 * q[1] + 4064 * q[2] + 1081344) >> 16); t[0] += q[0]; t[1] += q[1]; t[2] += q[2]; } c[x] = (u8)((-6596 * t[0] - 22189 * t[1] + 28784 * t[2] + 33685504) >> 18); c[x + 1] = (u8)((28784 * t[0] - 26145 * t[1] - 2639 * t[2] + 33685504) >> 18); } });
            b->Unlock(); good = did(b->SetCurrentLength(size)) && did(m.CreateSample(&s)) && did(s->AddBuffer(b)) && did(s->SetSampleTime(n * 10000000 / FPS)) && did(s->SetSampleDuration(10000000 / FPS)) && did(out->WriteSample(stream, s)); }
        letGo(s); letGo(b); n++; if (!good) ok = false; return good;
    }
    bool done() { if (!ok || !n) return false; ok = did(out->Finalize()); letGo(out); if (ok) ok = MoveFileExA(tmp.c_str(), path.c_str(), MOVEFILE_REPLACE_EXISTING) != 0; if (!ok) DeleteFileA(tmp.c_str()); return ok; }
};

// Plays a video through and hands over the brightness of every frame, w x h bytes
struct Mp4In {
    int w = 0, h = 0, frames = 0; double seconds = 0;
    template <class F> bool play(const char* path, F f) {
        Media::On sys; Media& m = Media::get(); if (!sys.mf) return false; IMFSourceReader* r = 0; IMFMediaType *t = 0, *is = 0; const DWORD V = (DWORD)MF_SOURCE_READER_FIRST_VIDEO_STREAM; UINT64 sz = 0; UINT32 stride = 0; UINT32 tall = 0;
        bool ok = SUCCEEDED(m.CreateSource(Media::wide(path).c_str(), 0, &r)) && SUCCEEDED(m.CreateMediaType(&t)) && SUCCEEDED(t->SetGUID(MF_MT_MAJOR_TYPE, MFMediaType_Video)) && SUCCEEDED(t->SetGUID(MF_MT_SUBTYPE, MFVideoFormat_NV12)) && SUCCEEDED(r->SetCurrentMediaType(V, 0, t)); std::vector<u8> y;
        auto shape = [&]() { letGo(is); if (FAILED(r->GetCurrentMediaType(V, &is)) || FAILED(is->GetUINT64(MF_MT_FRAME_SIZE, &sz))) return false; stride = (UINT32)(sz >> 32); tall = (UINT32)sz; UINT32 k = 0; if (SUCCEEDED(is->GetUINT32(MF_MT_DEFAULT_STRIDE, &k)) && (int)k > 0) stride = k; MFVideoArea a; w = (int)(sz >> 32); h = (int)(UINT32)sz; if (SUCCEEDED(is->GetBlob(MF_MT_MINIMUM_DISPLAY_APERTURE, (UINT8*)&a, sizeof a, 0))) { w = a.Area.cx; h = a.Area.cy; } return true; }; ok = ok && shape();
        while (ok) {
            DWORD fl = 0; LONGLONG at = 0; IMFSample* s = 0; if (FAILED(r->ReadSample(V, 0, 0, &fl, &at, &s))) { ok = false; break; } if (fl & MF_SOURCE_READERF_CURRENTMEDIATYPECHANGED) ok = shape();
            if (s) { IMFMediaBuffer* b = 0; BYTE* d = 0; DWORD n = 0; if (SUCCEEDED(s->ConvertToContiguousBuffer(&b)) && SUCCEEDED(b->Lock(&d, 0, &n))) { if (n >= (size_t)stride * h) { y.resize((size_t)w * h); for (int j = 0; j < h; j++) memcpy(&y[(size_t)j * w], d + (size_t)j * stride, w); f(frames, y); } else ok = false; b->Unlock(); } letGo(b); letGo(s); frames++; seconds = at / 1e7 + 1.0 / Mp4Out::FPS; } if (fl & MF_SOURCE_READERF_ENDOFSTREAM) break;
        }
        letGo(is); letGo(t); letGo(r); return ok;
    }
};
