// video.h - "--video out.mp4": records the game (picture and sound) into an H.264 + AAC mp4 with Windows' own
// Media Foundation encoders. The DLLs are loaded only when recording, so the game still runs on Windows without them.
// The low-res picture is scaled up by a whole number with nearest-neighbour, so the pixels stay square and sharp.
#pragma once
#include <mfapi.h>
#include <mfidl.h>
#include <mfreadwrite.h>

struct Video {
    typedef HRESULT(WINAPI* Startup_)(ULONG, DWORD); typedef HRESULT(WINAPI* Shutdown_)(); typedef HRESULT(WINAPI* MkType_)(IMFMediaType**); typedef HRESULT(WINAPI* MkSample_)(IMFSample**);
    typedef HRESULT(WINAPI* MkBuf_)(DWORD, IMFMediaBuffer**); typedef HRESULT(WINAPI* MkWriter_)(LPCWSTR, IMFByteStream*, IMFAttributes*, IMFSinkWriter**);
    Startup_ mfStartup = 0; Shutdown_ mfShutdown = 0; MkType_ mkType = 0; MkSample_ mkSample = 0; MkBuf_ mkBuf = 0; MkWriter_ mkWriter = 0;
    IMFSinkWriter* w = 0; DWORD vs = 0, as = 0; int OW = 0, OH = 0, K = 1, fps = 30; long long frames = 0, samples = 0; bool ok = false;
    static const int RATE = 44100;

    bool fail(const char* what, HRESULT h) { LOG("video: %s failed (0x%08x)", what, (unsigned)h); if (w) { w->Release(); w = 0; } ok = false; return false; }
    bool open(const char* path, int W, int H, int fps_) {
        fps = fps_; if (!load()) return false;
        CoInitializeEx(0, COINIT_APARTMENTTHREADED); HRESULT h = mfStartup(MF_VERSION, MFSTARTUP_FULL); if (FAILED(h)) return fail("MFStartup", h);
        return begin(path, W, H);
    }
    bool load() {
        HMODULE a = LoadLibraryA("mfplat.dll"), b = LoadLibraryA("mfreadwrite.dll"); if (!a || !b) { LOG("video: Media Foundation is not installed"); return false; }
        mfStartup = (Startup_)(void*)GetProcAddress(a, "MFStartup"); mfShutdown = (Shutdown_)(void*)GetProcAddress(a, "MFShutdown"); mkType = (MkType_)(void*)GetProcAddress(a, "MFCreateMediaType");
        mkSample = (MkSample_)(void*)GetProcAddress(a, "MFCreateSample"); mkBuf = (MkBuf_)(void*)GetProcAddress(a, "MFCreateMemoryBuffer"); mkWriter = (MkWriter_)(void*)GetProcAddress(b, "MFCreateSinkWriterFromURL");
        if (!mfStartup || !mfShutdown || !mkType || !mkSample || !mkBuf || !mkWriter) { LOG("video: Media Foundation entry points missing"); return false; }
        return true;
    }
    bool begin(const char* path, int W, int H) {
        HRESULT h; K =tmax(1, 720 / tmax(1, H)); OW = (W * K) & ~1; OH = (H * K) & ~1;
        wchar_t wp[MAX_PATH]; MultiByteToWideChar(CP_ACP, 0, path, -1, wp, MAX_PATH); DeleteFileW(wp);
        if (FAILED(h = mkWriter(wp, 0, 0, &w))) return fail("creating the writer", h);
        IMFMediaType* t = 0;
        mkType(&t); t->SetGUID(MF_MT_MAJOR_TYPE, MFMediaType_Video); t->SetGUID(MF_MT_SUBTYPE, MFVideoFormat_H264); t->SetUINT32(MF_MT_AVG_BITRATE, 4500000); t->SetUINT32(MF_MT_INTERLACE_MODE, MFVideoInterlace_Progressive);
        MFSetAttributeSize(t, MF_MT_FRAME_SIZE, OW, OH); MFSetAttributeRatio(t, MF_MT_FRAME_RATE, fps, 1); MFSetAttributeRatio(t, MF_MT_PIXEL_ASPECT_RATIO, 1, 1); h = w->AddStream(t, &vs); t->Release(); if (FAILED(h)) return fail("the H.264 stream", h);
        mkType(&t); t->SetGUID(MF_MT_MAJOR_TYPE, MFMediaType_Video); t->SetGUID(MF_MT_SUBTYPE, MFVideoFormat_RGB32); t->SetUINT32(MF_MT_INTERLACE_MODE, MFVideoInterlace_Progressive); t->SetUINT32(MF_MT_DEFAULT_STRIDE, (UINT32)(OW * 4));
        MFSetAttributeSize(t, MF_MT_FRAME_SIZE, OW, OH); MFSetAttributeRatio(t, MF_MT_FRAME_RATE, fps, 1); MFSetAttributeRatio(t, MF_MT_PIXEL_ASPECT_RATIO, 1, 1); h = w->SetInputMediaType(vs, t, 0); t->Release(); if (FAILED(h)) return fail("the picture input", h);
        mkType(&t); t->SetGUID(MF_MT_MAJOR_TYPE, MFMediaType_Audio); t->SetGUID(MF_MT_SUBTYPE, MFAudioFormat_AAC); t->SetUINT32(MF_MT_AUDIO_BITS_PER_SAMPLE, 16); t->SetUINT32(MF_MT_AUDIO_SAMPLES_PER_SECOND, RATE); t->SetUINT32(MF_MT_AUDIO_NUM_CHANNELS, 2); t->SetUINT32(MF_MT_AUDIO_AVG_BYTES_PER_SECOND, 24000);
        h = w->AddStream(t, &as); t->Release(); if (FAILED(h)) return fail("the AAC stream", h);
        mkType(&t); t->SetGUID(MF_MT_MAJOR_TYPE, MFMediaType_Audio); t->SetGUID(MF_MT_SUBTYPE, MFAudioFormat_PCM); t->SetUINT32(MF_MT_AUDIO_BITS_PER_SAMPLE, 16); t->SetUINT32(MF_MT_AUDIO_SAMPLES_PER_SECOND, RATE); t->SetUINT32(MF_MT_AUDIO_NUM_CHANNELS, 2);
        t->SetUINT32(MF_MT_AUDIO_BLOCK_ALIGNMENT, 4); t->SetUINT32(MF_MT_AUDIO_AVG_BYTES_PER_SECOND, RATE * 4); h = w->SetInputMediaType(as, t, 0); t->Release(); if (FAILED(h)) return fail("the sound input", h);
        if (FAILED(h = w->BeginWriting())) return fail("BeginWriting", h);
        ok = true; LOG("video: recording %s at %dx%d, %d fps", path, OW, OH, fps); return true;
    }
    bool put(DWORD stream, const void* data, DWORD bytes, long long t0, long long dur) {
        IMFMediaBuffer* b = 0; IMFSample* s = 0; if (FAILED(mkBuf(bytes, &b))) return false; BYTE* d = 0; b->Lock(&d, 0, 0); memcpy(d, data, bytes); b->Unlock(); b->SetCurrentLength(bytes);
        mkSample(&s); s->AddBuffer(b); s->SetSampleTime(t0); s->SetSampleDuration(dur); HRESULT h = w->WriteSample(stream, s); s->Release(); b->Release(); if (FAILED(h)) { fail("WriteSample", h); return false; } return true;
    }
    void frame(const u8* rgba, int W, int H) {   // one picture, RGBA rows from the renderer's readback
        if (!ok) return; static std::vector<u32> px; px.resize((size_t)OW * OH);
        for (int y = 0; y < OH; y++) { const u8* row = rgba + (size_t)tmin(y / K, H - 1) * W * 4; u32* o = &px[(size_t)y * OW]; for (int x = 0; x < OW; x++) { const u8* s = row + tmin(x / K, W - 1) * 4; o[x] = 0xff000000u | (u32)s[0] << 16 | (u32)s[1] << 8 | s[2]; } }
        put(vs, px.data(), (DWORD)(px.size() * 4), frames * 10000000LL / fps, 10000000LL / fps); frames++;
    }
    void sound(const short* lr, int n) {   // n stereo samples
        if (!ok || n <= 0) return; put(as, lr, (DWORD)(n * 4), samples * 10000000LL / RATE, n * 10000000LL / RATE); samples += n;
    }
    void close() { if (w) { HRESULT h = ok ? w->Finalize() : S_OK; w->Release(); w = 0; LOG("video: %lld frames written%s", frames, SUCCEEDED(h) ? "" : ", but finishing the file FAILED"); } if (mfShutdown) mfShutdown(); ok = false; }
};
static Video g_video;

// --vidcheck in.mp4 out.bmp N: decode frame N of a recording back to a picture (to check the file reads back the right way up)
static bool videoCheck(const char* mp4, const char* bmp, int nth) {
    HMODULE a = LoadLibraryA("mfplat.dll"), b = LoadLibraryA("mfreadwrite.dll"); if (!a || !b) return false;
    typedef HRESULT(WINAPI* Rd_)(LPCWSTR, IMFAttributes*, IMFSourceReader**); Rd_ mkReader = (Rd_)(void*)GetProcAddress(b, "MFCreateSourceReaderFromURL"); Video v;
    if (!mkReader || !v.load()) return false; CoInitializeEx(0, COINIT_APARTMENTTHREADED); v.mfStartup(MF_VERSION, MFSTARTUP_FULL);
    wchar_t wp[MAX_PATH]; MultiByteToWideChar(CP_ACP, 0, mp4, -1, wp, MAX_PATH); IMFSourceReader* r = 0; IMFAttributes* at = 0;
    typedef HRESULT(WINAPI* At_)(IMFAttributes**, UINT32); At_ mkAt = (At_)(void*)GetProcAddress(a, "MFCreateAttributes"); if (mkAt) { mkAt(&at, 1); at->SetUINT32(MF_SOURCE_READER_ENABLE_VIDEO_PROCESSING, TRUE); }
    if (FAILED(mkReader(wp, at, &r))) { LOG("vidcheck: cannot open %s", mp4); return false; }
    IMFMediaType* t = 0; v.mkType(&t); t->SetGUID(MF_MT_MAJOR_TYPE, MFMediaType_Video); t->SetGUID(MF_MT_SUBTYPE, MFVideoFormat_RGB32); HRESULT h = r->SetCurrentMediaType((DWORD)MF_SOURCE_READER_FIRST_VIDEO_STREAM, 0, t); t->Release(); if (FAILED(h)) { LOG("vidcheck: no RGB32 output (0x%08x)", (unsigned)h); return false; }
    IMFMediaType* cur = 0; r->GetCurrentMediaType((DWORD)MF_SOURCE_READER_FIRST_VIDEO_STREAM, &cur); UINT32 w = 0, hh = 0; MFGetAttributeSize(cur, MF_MT_FRAME_SIZE, &w, &hh); cur->Release();
    int got = 0; long long ts = 0; for (int i = 0; i < 2000; i++) { DWORD si, fl; IMFSample* s = 0; if (FAILED(r->ReadSample((DWORD)MF_SOURCE_READER_FIRST_VIDEO_STREAM, 0, &si, &fl, &ts, &s)) || (fl & MF_SOURCE_READERF_ENDOFSTREAM)) break; if (!s) continue;
        if (got++ == nth) { IMFMediaBuffer* mb = 0; s->ConvertToContiguousBuffer(&mb); BYTE* d = 0; DWORD n = 0; mb->Lock(&d, 0, &n);
            BITMAPFILEHEADER fh = {}; BITMAPINFOHEADER ih = {}; ih.biSize = sizeof ih; ih.biWidth = (LONG)w; ih.biHeight = -(LONG)hh; ih.biPlanes = 1; ih.biBitCount = 32; ih.biSizeImage = w * hh * 4; fh.bfType = 0x4D42; fh.bfOffBits = sizeof fh + sizeof ih; fh.bfSize = fh.bfOffBits + ih.biSizeImage;
            FILE* f = fopen(bmp, "wb"); if (f) { fwrite(&fh, sizeof fh, 1, f); fwrite(&ih, sizeof ih, 1, f); fwrite(d, 1, tmin((DWORD)ih.biSizeImage, n), f); fclose(f); } mb->Unlock(); mb->Release(); }
        s->Release(); }
    LOG("vidcheck: %s is %ux%u, %d frames, last at %.2f s", mp4, w, hh, got, ts / 1e7); r->Release(); return got > 0;
}
