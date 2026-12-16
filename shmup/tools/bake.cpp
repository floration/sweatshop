// bake.cpp - build-time tool (build.bat compiles and runs it): cuts a seamless loop out of a REAPER render and stores it
// as AAC at 96 kbit/s with Windows' Media Foundation encoder, in assets\music_<name>.dgm, which the exe carries as a
// resource. Usage: bake in.wav out.dgm loopStartSeconds loopLengthSeconds
//
// .dgm: "DGM1", rate, loop frames, lead-in frames, fingerprint length N, N mono samples of the loop's start,
// AAC byte count, then the .m4a itself. The encoded audio is: the last half second before the loop, the loop, and the
// half second after it, so the decoder has real audio round the seam; the game finds the loop start with the fingerprint.
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <mfapi.h>
#include <mfidl.h>
#include <mfreadwrite.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <string>
#include "../src/mfdecode.h"

static unsigned rd16(const unsigned char* p) { return p[0] | (p[1] << 8); }
static unsigned rd32(const unsigned char* p) { return p[0] | (p[1] << 8) | (p[2] << 16) | ((unsigned)p[3] << 24); }

static bool readWav(const char* path, std::vector<float>& out, int& rate) {
    FILE* f = fopen(path, "rb"); if (!f) return false;
    fseek(f, 0, SEEK_END); long n = ftell(f); fseek(f, 0, SEEK_SET);
    std::vector<unsigned char> d((size_t)n); if (fread(d.data(), 1, (size_t)n, f) != (size_t)n) { fclose(f); return false; } fclose(f);
    if (n < 44 || memcmp(&d[0], "RIFF", 4) || memcmp(&d[8], "WAVE", 4)) return false;
    int fmt = 0, ch = 0, bits = 0; const unsigned char* data = 0; size_t dlen = 0; size_t o = 12;
    while (o + 8 <= d.size()) {
        unsigned len = rd32(&d[o + 4]);
        if (!memcmp(&d[o], "fmt ", 4)) { fmt = rd16(&d[o + 8]); ch = rd16(&d[o + 10]); rate = rd32(&d[o + 12]); bits = rd16(&d[o + 22]); if (fmt == 0xFFFE && len >= 40) fmt = rd16(&d[o + 32]); }
        if (!memcmp(&d[o], "data", 4)) { data = &d[o + 8]; dlen = d.size() - o - 8; if (len < dlen) dlen = len; break; }
        o += 8 + (size_t)len + (len & 1);
    }
    if (!data || ch < 1 || (bits != 16 && bits != 24 && bits != 32)) return false;
    size_t bpf = (size_t)ch * bits / 8, fr = dlen / bpf; out.resize(fr * 2);
    for (size_t i = 0; i < fr; i++) for (int c = 0; c < 2; c++) {
        const unsigned char* p = data + i * bpf + (size_t)(c < ch ? c : 0) * (bits / 8); float v;
        if (bits == 16) v = (short)rd16(p) / 32768.0f;
        else if (bits == 24) v = ((int)((p[0] << 8) | (p[1] << 16) | ((unsigned)p[2] << 24)) >> 8) / 8388608.0f;
        else if (fmt == 3) { float x; memcpy(&x, p, 4); v = x; }
        else v = (int)rd32(p) / 2147483648.0f;
        out[i * 2 + c] = v;
    }
    return true;
}

int main(int argc, char** argv) {
    if (argc < 5) { printf("usage: bake in.wav out.dgm start len\n"); return 1; }
    std::vector<float> w; int rate = 0;
    if (!readWav(argv[1], w, rate)) { printf("bake: can't read %s\n", argv[1]); return 1; }
    if (rate != 44100 && rate != 48000) { printf("bake: %s is %d Hz, the AAC encoder wants 44100 or 48000\n", argv[1], rate); return 1; }
    long total = (long)(w.size() / 2), start = (long)(atof(argv[3]) * rate + .5), len = (long)(atof(argv[4]) * rate + .5), pre = rate / 2, post = rate / 2;
    if (start - pre < 0 || start + len + post > total) { printf("bake: loop %ld+%ld is outside the %ld frame render\n", start, len, total); return 1; }
    long n = pre + len + post;
    std::vector<short> pcm((size_t)n * 2);
    for (long i = 0; i < n * 2; i++) { float v = w[(size_t)(start - pre) * 2 + i] * 32767.0f; pcm[i] = (short)(v > 32767 ? 32767 : v < -32768 ? -32768 : v); }
    const int FPN = 2048; short fp[FPN];
    for (int i = 0; i < FPN; i++) fp[i] = (short)(((int)pcm[(size_t)(pre + i) * 2] + pcm[(size_t)(pre + i) * 2 + 1]) / 2);

    CoInitializeEx(0, COINIT_MULTITHREADED);
    if (FAILED(MFStartup(MF_VERSION, MFSTARTUP_FULL))) { printf("bake: Media Foundation won't start\n"); return 1; }
    std::string tmp = std::string(argv[2]) + ".m4a"; std::wstring wtmp(tmp.begin(), tmp.end()); DeleteFileA(tmp.c_str());
    IMFAttributes* at = 0; MFCreateAttributes(&at, 1); at->SetGUID(MF_TRANSCODE_CONTAINERTYPE, MFTranscodeContainerType_MPEG4);
    IMFSinkWriter* sw = 0; HRESULT hr = MFCreateSinkWriterFromURL(wtmp.c_str(), 0, at, &sw);
    if (FAILED(hr)) { printf("bake: no sink writer (0x%08lx)\n", (unsigned long)hr); return 1; }
    IMFMediaType* ot = 0; MFCreateMediaType(&ot);
    ot->SetGUID(MF_MT_MAJOR_TYPE, MFMediaType_Audio); ot->SetGUID(MF_MT_SUBTYPE, MFAudioFormat_AAC);
    ot->SetUINT32(MF_MT_AUDIO_BITS_PER_SAMPLE, 16); ot->SetUINT32(MF_MT_AUDIO_SAMPLES_PER_SECOND, rate); ot->SetUINT32(MF_MT_AUDIO_NUM_CHANNELS, 2);
    ot->SetUINT32(MF_MT_AUDIO_AVG_BYTES_PER_SECOND, 12000);
    DWORD si = 0; hr = sw->AddStream(ot, &si); if (FAILED(hr)) { printf("bake: AAC stream refused (0x%08lx)\n", (unsigned long)hr); return 1; }
    IMFMediaType* it = 0; MFCreateMediaType(&it);
    it->SetGUID(MF_MT_MAJOR_TYPE, MFMediaType_Audio); it->SetGUID(MF_MT_SUBTYPE, MFAudioFormat_PCM);
    it->SetUINT32(MF_MT_AUDIO_BITS_PER_SAMPLE, 16); it->SetUINT32(MF_MT_AUDIO_SAMPLES_PER_SECOND, rate); it->SetUINT32(MF_MT_AUDIO_NUM_CHANNELS, 2);
    it->SetUINT32(MF_MT_AUDIO_BLOCK_ALIGNMENT, 4); it->SetUINT32(MF_MT_AUDIO_AVG_BYTES_PER_SECOND, rate * 4);
    hr = sw->SetInputMediaType(si, it, 0); if (FAILED(hr)) { printf("bake: PCM input refused (0x%08lx)\n", (unsigned long)hr); return 1; }
    sw->BeginWriting();
    const long CH = 4096;
    for (long f0 = 0; f0 < n; f0 += CH) {
        long cnt = n - f0 < CH ? n - f0 : CH; DWORD bytes = (DWORD)cnt * 4;
        IMFMediaBuffer* b = 0; MFCreateMemoryBuffer(bytes, &b); BYTE* p = 0; b->Lock(&p, 0, 0); memcpy(p, &pcm[(size_t)f0 * 2], bytes); b->Unlock(); b->SetCurrentLength(bytes);
        IMFSample* s = 0; MFCreateSample(&s); s->AddBuffer(b);
        s->SetSampleTime((LONGLONG)f0 * 10000000 / rate); s->SetSampleDuration((LONGLONG)cnt * 10000000 / rate);
        hr = sw->WriteSample(si, s); s->Release(); b->Release();
        if (FAILED(hr)) { printf("bake: encode failed (0x%08lx)\n", (unsigned long)hr); return 1; }
    }
    hr = sw->Finalize(); sw->Release(); ot->Release(); it->Release(); at->Release();
    if (FAILED(hr)) { printf("bake: finalize failed (0x%08lx)\n", (unsigned long)hr); return 1; }

    FILE* f = fopen(tmp.c_str(), "rb"); if (!f) { printf("bake: no .m4a written\n"); return 1; }
    fseek(f, 0, SEEK_END); long an = ftell(f); fseek(f, 0, SEEK_SET); std::vector<unsigned char> aac((size_t)an); fread(aac.data(), 1, (size_t)an, f); fclose(f); DeleteFileA(tmp.c_str());

    // check it the way the game will: decode, find the loop, and compare
    std::vector<short> back; unsigned brate = 0; float corr = 0; long at0 = -1;
    if (mfDecode(aac.data(), aac.size(), back, brate)) at0 = mfAlign(back, pre, fp, FPN, &corr);
    printf("bake: %s  loop %.2f s, %ld bytes AAC, decoded %zu frames, loop found at %ld (lead-in %ld, match %.3f)\n", argv[2], len / (double)rate, an, back.size() / 2, at0, pre, corr);
    if (corr < .9f) { printf("bake: the decoded loop doesn't match the original\n"); return 1; }

    f = fopen(argv[2], "wb"); if (!f) { printf("bake: can't write %s\n", argv[2]); return 1; }
    unsigned hdr[4] = { (unsigned)rate, (unsigned)len, (unsigned)pre, (unsigned)FPN }; unsigned an32 = (unsigned)an;
    fwrite("DGM1", 1, 4, f); fwrite(hdr, 4, 4, f); fwrite(fp, 2, FPN, f); fwrite(&an32, 4, 1, f); fwrite(aac.data(), 1, aac.size(), f); fclose(f);
    MFShutdown(); CoUninitialize();
    return 0;
}
