// mfdecode.h - the music is stored as AAC (.m4a) and decoded with Windows' own Media Foundation, loaded at run time
// so the game still starts (silently) on Windows editions that ship without it. Shared by the game and tools\bake.cpp.
#pragma once
#include <windows.h>
#include <mfapi.h>
#include <mfidl.h>
#include <mfreadwrite.h>
#include <shlwapi.h>
#include <math.h>
#include <vector>

struct MFDyn {
    bool ok = false;
    HRESULT(WINAPI* Startup)(ULONG, DWORD) = 0;
    HRESULT(WINAPI* CreateMediaType)(IMFMediaType**) = 0;
    HRESULT(WINAPI* CreateMFByteStreamOnStream)(IStream*, IMFByteStream**) = 0;
    HRESULT(WINAPI* CreateSourceReaderFromByteStream)(IMFByteStream*, IMFAttributes*, IMFSourceReader**) = 0;
};
static MFDyn& mfdyn() {
    static MFDyn d; static bool tried = false;
    if (tried) return d;
    tried = true;
    HMODULE p = LoadLibraryA("mfplat.dll"), r = LoadLibraryA("mfreadwrite.dll");
    if (!p || !r) return d;
    d.Startup = (HRESULT(WINAPI*)(ULONG, DWORD))(void*)GetProcAddress(p, "MFStartup");
    d.CreateMediaType = (HRESULT(WINAPI*)(IMFMediaType**))(void*)GetProcAddress(p, "MFCreateMediaType");
    d.CreateMFByteStreamOnStream = (HRESULT(WINAPI*)(IStream*, IMFByteStream**))(void*)GetProcAddress(p, "MFCreateMFByteStreamOnStream");
    d.CreateSourceReaderFromByteStream = (HRESULT(WINAPI*)(IMFByteStream*, IMFAttributes*, IMFSourceReader**))(void*)GetProcAddress(r, "MFCreateSourceReaderFromByteStream");
    d.ok = d.Startup && d.CreateMediaType && d.CreateMFByteStreamOnStream && d.CreateSourceReaderFromByteStream && SUCCEEDED(d.Startup(MF_VERSION, MFSTARTUP_FULL));
    return d;
}

// an in-memory .m4a to 16-bit stereo PCM. COM must be initialised on the calling thread.
static bool mfDecode(const void* data, size_t n, std::vector<short>& out, unsigned& rate) {
    MFDyn& m = mfdyn(); out.clear(); rate = 44100;
    if (!m.ok) return false;
    IStream* st = SHCreateMemStream((const BYTE*)data, (UINT)n);
    if (!st) return false;
    IMFByteStream* bs = 0;
    if (FAILED(m.CreateMFByteStreamOnStream(st, &bs))) { st->Release(); return false; }
    IMFAttributes* ba = 0;
    if (SUCCEEDED(bs->QueryInterface(IID_IMFAttributes, (void**)&ba))) { ba->SetString(MF_BYTESTREAM_CONTENT_TYPE, L"audio/mp4"); ba->Release(); }
    IMFSourceReader* rd = 0; bool ok = false;
    if (SUCCEEDED(m.CreateSourceReaderFromByteStream(bs, 0, &rd))) {
        IMFMediaType* mt = 0;
        rd->SetStreamSelection((DWORD)MF_SOURCE_READER_ALL_STREAMS, FALSE);
        rd->SetStreamSelection((DWORD)MF_SOURCE_READER_FIRST_AUDIO_STREAM, TRUE);
        if (SUCCEEDED(m.CreateMediaType(&mt))) {
            mt->SetGUID(MF_MT_MAJOR_TYPE, MFMediaType_Audio); mt->SetGUID(MF_MT_SUBTYPE, MFAudioFormat_PCM); mt->SetUINT32(MF_MT_AUDIO_BITS_PER_SAMPLE, 16);
            if (SUCCEEDED(rd->SetCurrentMediaType((DWORD)MF_SOURCE_READER_FIRST_AUDIO_STREAM, 0, mt))) {
                IMFMediaType* cur = 0; UINT32 ch = 2, sr = 44100;
                if (SUCCEEDED(rd->GetCurrentMediaType((DWORD)MF_SOURCE_READER_FIRST_AUDIO_STREAM, &cur))) { cur->GetUINT32(MF_MT_AUDIO_NUM_CHANNELS, &ch); cur->GetUINT32(MF_MT_AUDIO_SAMPLES_PER_SECOND, &sr); cur->Release(); }
                rate = sr; if (ch < 1) ch = 1;
                out.reserve((size_t)sr * 2 * 60);
                for (;;) {
                    DWORD flags = 0; IMFSample* s = 0;
                    if (FAILED(rd->ReadSample((DWORD)MF_SOURCE_READER_FIRST_AUDIO_STREAM, 0, 0, &flags, 0, &s))) break;
                    if (s) {
                        IMFMediaBuffer* b = 0;
                        if (SUCCEEDED(s->ConvertToContiguousBuffer(&b))) {
                            BYTE* p = 0; DWORD len = 0;
                            if (SUCCEEDED(b->Lock(&p, 0, &len))) {
                                const short* q = (const short*)p; size_t fr = len / (2 * ch);
                                for (size_t i = 0; i < fr; i++) { short l = q[i * ch], r2 = ch > 1 ? q[i * ch + 1] : l; out.push_back(l); out.push_back(r2); }
                                b->Unlock();
                            }
                            b->Release();
                        }
                        s->Release();
                    }
                    if (flags & (MF_SOURCE_READERF_ENDOFSTREAM | MF_SOURCE_READERF_ERROR)) break;
                }
                ok = !out.empty();
            }
            mt->Release();
        }
        rd->Release();
    }
    bs->Release(); st->Release();
    return ok;
}

// The codec puts an unknown start-up delay in front of the audio, so the bake stores the first samples of the loop
// (mono) and this finds where they ended up: the offset with the best normalised correlation near 'expect'.
static long mfAlign(const std::vector<short>& pcm, long expect, const short* fp, int fpn, float* corr) {
    long frames = (long)(pcm.size() / 2), best = expect; double bc = -2, sff = 0;
    for (int i = 0; i < fpn; i++) sff += (double)fp[i] * fp[i];
    for (long o = expect > 4096 ? expect - 4096 : 0; o <= expect + 8192 && o + fpn <= frames; o++) {
        double sxy = 0, syy = 0;
        for (int i = 0; i < fpn; i++) { double y = ((double)pcm[(size_t)(o + i) * 2] + pcm[(size_t)(o + i) * 2 + 1]) * .5; sxy += y * fp[i]; syy += y * y; }
        double c = sxy / sqrt(syy * sff + 1e-9);
        if (c > bc) { bc = c; best = o; }
    }
    if (corr) *corr = (float)bc;
    return best;
}
