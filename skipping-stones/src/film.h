// film.h - with the word film in obj\autotest: the same stone thrown four times, badly, normally, well and perfectly, written with its sound to
// test_results\throws.mp4 (with the word swings: sidearm, three-quarter, overhand and underhand, swings.mp4). The throws go in as mouse movements and key presses with times, the way a player's do. The encoders are the ones
// that come with Windows (Media Foundation).
#pragma once
// base.h took these two words back from Windows, whose own headers still need them
#define near
#define far
#include <objbase.h>
#include <mfapi.h>
#include <mfidl.h>
#include <mfreadwrite.h>
#include <mferror.h>
#include <codecapi.h>
#undef near
#undef far
#include <emmintrin.h>
#include <smmintrin.h>

struct Mp4 {
    IMFSinkWriter* w = 0; DWORD vs = 0, as = 0; int W = 0, H = 0, fps = 60; LONGLONG frames = 0, samples = 0; HRESULT hr = S_OK; HMODULE plat = 0, rw = 0; std::vector<u8> nv;
    template<class F> static F get(HMODULE m, const char* n) { return (F)(void*)GetProcAddress(m, n); }
    HRESULT type(IMFMediaType** t, GUID major, GUID sub) { HRESULT h = get<HRESULT(WINAPI*)(IMFMediaType**)>(plat, "MFCreateMediaType")(t); if (SUCCEEDED(h)) { (*t)->SetGUID(MF_MT_MAJOR_TYPE, major); (*t)->SetGUID(MF_MT_SUBTYPE, sub); } return h; }
    void ok(HRESULT h, const char* what) { if (FAILED(h) && SUCCEEDED(hr)) { hr = h; LOG("PROBLEM: film: %s failed, %08lx", what, (unsigned long)h); } }
    bool open(const wchar_t* path, int w_, int h_, int fps_, int bits) {
        CoInitializeEx(0, COINIT_MULTITHREADED); plat = LoadLibraryA("mfplat.dll"); rw = LoadLibraryA("mfreadwrite.dll"); if (!plat || !rw) { LOG("PROBLEM: film: this Windows has no Media Foundation"); return false; } ok(get<HRESULT(WINAPI*)(ULONG, DWORD)>(plat, "MFStartup")(MF_VERSION, 0), "MFStartup"); if (FAILED(hr)) return false;
        W = w_; H = h_; fps = fps_; nv.resize(W * H * 3 / 2); ok(get<HRESULT(WINAPI*)(LPCWSTR, IMFByteStream*, IMFAttributes*, IMFSinkWriter**)>(rw, "MFCreateSinkWriterFromURL")(path, 0, 0, &w), "sink writer"); if (!w) return false; IMFMediaType *o = 0, *i = 0; IMFAttributes* e = 0;
        auto video = [&](IMFMediaType* t) { t->SetUINT64(MF_MT_FRAME_SIZE, ((UINT64)W << 32) | H); t->SetUINT64(MF_MT_FRAME_RATE, ((UINT64)fps << 32) | 1); t->SetUINT64(MF_MT_PIXEL_ASPECT_RATIO, (1ull << 32) | 1); t->SetUINT32(MF_MT_INTERLACE_MODE, MFVideoInterlace_Progressive); t->SetUINT32(MF_MT_YUV_MATRIX, MFVideoTransferMatrix_BT709); t->SetUINT32(MF_MT_VIDEO_PRIMARIES, MFVideoPrimaries_BT709); t->SetUINT32(MF_MT_TRANSFER_FUNCTION, MFVideoTransFunc_709); t->SetUINT32(MF_MT_VIDEO_NOMINAL_RANGE, MFNominalRange_16_235); };
        type(&o, MFMediaType_Video, MFVideoFormat_H264); video(o); o->SetUINT32(MF_MT_AVG_BITRATE, bits); o->SetUINT32(MF_MT_MPEG2_PROFILE, eAVEncH264VProfile_High); ok(w->AddStream(o, &vs), "video stream");
        type(&i, MFMediaType_Video, MFVideoFormat_NV12); video(i); i->SetUINT32(MF_MT_DEFAULT_STRIDE, W); get<HRESULT(WINAPI*)(IMFAttributes**, UINT32)>(plat, "MFCreateAttributes")(&e, 6); e->SetUINT32(CODECAPI_AVEncCommonRateControlMode, eAVEncCommonRateControlMode_PeakConstrainedVBR); e->SetUINT32(CODECAPI_AVEncCommonMeanBitRate, bits); e->SetUINT32(CODECAPI_AVEncCommonMaxBitRate, bits * 5 / 2); e->SetUINT32(CODECAPI_AVEncCommonQualityVsSpeed, 100); e->SetUINT32(CODECAPI_AVEncMPVGOPSize, fps * 4); e->SetUINT32(CODECAPI_AVEncMPVDefaultBPictureCount, 2); HRESULT h = w->SetInputMediaType(vs, i, e); if (FAILED(h)) { LOG("film: plain encoder settings (%08lx)", (unsigned long)h); h = w->SetInputMediaType(vs, i, 0); } ok(h, "video input"); o->Release(); i->Release(); e->Release();
        auto sound_ = [&](IMFMediaType* t) { t->SetUINT32(MF_MT_AUDIO_BITS_PER_SAMPLE, 16); t->SetUINT32(MF_MT_AUDIO_SAMPLES_PER_SECOND, Audio::RATE); t->SetUINT32(MF_MT_AUDIO_NUM_CHANNELS, 2); };
        type(&o, MFMediaType_Audio, MFAudioFormat_AAC); sound_(o); o->SetUINT32(MF_MT_AUDIO_AVG_BYTES_PER_SECOND, 16000); ok(w->AddStream(o, &as), "sound stream"); type(&i, MFMediaType_Audio, MFAudioFormat_PCM); sound_(i); i->SetUINT32(MF_MT_AUDIO_BLOCK_ALIGNMENT, 4); i->SetUINT32(MF_MT_AUDIO_AVG_BYTES_PER_SECOND, Audio::RATE * 4); ok(w->SetInputMediaType(as, i, 0), "sound input"); o->Release(); i->Release(); ok(w->BeginWriting(), "begin"); return SUCCEEDED(hr);
    }
    void put(DWORD stream, const void* p, DWORD n, LONGLONG at, LONGLONG len_) { if (FAILED(hr)) return; IMFMediaBuffer* b = 0; IMFSample* s = 0; BYTE* d = 0; ok(get<HRESULT(WINAPI*)(DWORD, IMFMediaBuffer**)>(plat, "MFCreateMemoryBuffer")(n, &b), "buffer"); ok(get<HRESULT(WINAPI*)(IMFSample**)>(plat, "MFCreateSample")(&s), "sample"); if (FAILED(hr)) return; b->Lock(&d, 0, 0); memcpy(d, p, n); b->Unlock(); b->SetCurrentLength(n); s->AddBuffer(b); s->SetSampleTime(at); s->SetSampleDuration(len_); ok(w->WriteSample(stream, s), "write"); s->Release(); b->Release(); }
    void frame(const std::vector<u8>& rgb_) {   // 3 bytes a pixel, to NV12 with the BT.709 numbers
        for (int y = 0; y < H; y++) for (int x = 0; x < W; x++) { const u8* c = &rgb_[(y * W + x) * 3]; nv[y * W + x] = (u8)(16.5f + .18259f * c[0] + .61423f * c[1] + .06201f * c[2]); }
        for (int y = 0; y < H / 2; y++) for (int x = 0; x < W / 2; x++) { float r = 0, g = 0, b = 0; for (int k = 0; k < 4; k++) { const u8* c = &rgb_[((y * 2 + (k >> 1)) * W + x * 2 + (k & 1)) * 3]; r += c[0]; g += c[1]; b += c[2]; } r *= .25f; g *= .25f; b *= .25f; u8* q = &nv[(H + y) * W + x * 2]; q[0] = (u8)(128.5f - .10064f * r - .33857f * g + .43922f * b); q[1] = (u8)(128.5f + .43922f * r - .39894f * g - .04027f * b); }
        const LONGLONG a = frames * 10000000 / fps, e = (frames + 1) * 10000000 / fps; put(vs, nv.data(), (DWORD)nv.size(), a, e - a); frames++;
    }
    void sound(const short* s, int n) { const LONGLONG a = samples * 10000000 / Audio::RATE, e = (samples + n) * 10000000 / Audio::RATE; put(as, s, n * 4, a, e - a); samples += n; }
    void close() { if (w) { ok(w->Finalize(), "finalize"); w->Release(); w = 0; } }
    // plays the finished file back: how long it is, and some of its pictures as they come out of the decoder
    void look(const wchar_t* path) {
        IMFSourceReader* r = 0; IMFAttributes* e = 0; get<HRESULT(WINAPI*)(IMFAttributes**, UINT32)>(plat, "MFCreateAttributes")(&e, 1); e->SetUINT32(MF_SOURCE_READER_ENABLE_VIDEO_PROCESSING, TRUE); ok(get<HRESULT(WINAPI*)(LPCWSTR, IMFAttributes*, IMFSourceReader**)>(rw, "MFCreateSourceReaderFromURL")(path, e, &r), "reading it back"); if (!r) return; IMFMediaType* t = 0; type(&t, MFMediaType_Video, MFVideoFormat_RGB32); ok(r->SetCurrentMediaType((DWORD)MF_SOURCE_READER_FIRST_VIDEO_STREAM, 0, t), "decoder"); t->Release();
        int n = 0, w0 = R.W, h0 = R.H; LONGLONG last = 0; for (;;) { DWORD fl = 0; LONGLONG at = 0; IMFSample* s = 0; if (FAILED(r->ReadSample((DWORD)MF_SOURCE_READER_FIRST_VIDEO_STREAM, 0, 0, &fl, &at, &s))) { LOG("PROBLEM: film: decoding"); break; } if (s) { last = at; if (n % 120 == 60) { IMFMediaBuffer* b = 0; BYTE* d = 0; DWORD l = 0; s->ConvertToContiguousBuffer(&b); b->Lock(&d, 0, &l); if (l >= (DWORD)(W * H * 4)) { for (int i = 0; i < W * H; i++) { R.readback.p[i * 4] = d[i * 4 + 2]; R.readback.p[i * 4 + 1] = d[i * 4 + 1]; R.readback.p[i * 4 + 2] = d[i * 4]; } char p[MAX_PATH]; snprintf(p, sizeof p, "%stest_results\\film_%04d.png", g_dir.c_str(), n); R.W = W; R.H = H; R.writePng(p); R.W = w0; R.H = h0; } b->Unlock(); b->Release(); } n++; s->Release(); } if (fl & MF_SOURCE_READERF_ENDOFSTREAM) break; }
        r->Release(); e->Release(); LOG("film: read back, %d pictures of %d, %.1f s%s", n, (int)frames, last * 1e-7, n == (int)frames ? "" : " PROBLEM");
    }
};

struct Take { const char* name; float pace, sloppy, shaky, body; int aim; u32 seed; int kind, n; int skips; float slot; };   // slot: 1 overhand, -1 underhand. body: how sloppy the keys are. aim: this many skips are typical for it
struct Film {
    Mp4 mp; Life beasts; Ripples clean; std::vector<Loose> loose; std::vector<u8> rgb_, copy; short snd[Audio::N * 2]; static const int W = 1280, H = 720;
    void begin(const Take& T) {
        L = beasts; G.rings = clean; WD.loose = loose; G.fly.clear(); G.drops.clear(); G.watch = -1; G.simT = 100; G.acc = 0; G.tickN = 0; G.clock = 50; G.tally = 0; G.tallyA = G.tallyHold = 0; G.arm = ArmSim(); G.armOn = G.bodyF = G.sideLook = G.upLook = G.leanLook = 0; G.handT = 0; G.sDown = G.tracing = G.letting = G.turning = G.lockKeys = false; G.still = -1; G.nearK = 0; G.grip = G.gripNow = 16; G.nudged = 0; G.watchFor = 0; G.bob = 0; G.in.clear(); g_rng = 4711; give(T.kind, T.n); stand(0, 1.2f, 0, -8);
    }
    static void half(const u8* s, u8* o) {   // 1920x1080 to 1280x720: every 3 by 3 pixels become 2 by 2
        g_pool.parallelFor(H, [&](int y, int) { int sy = y / 2 * 3 + (y & 1); int wy0 = y & 1 ? 1 : 2, wy1 = 3 - wy0; const u8 *a = s + (size_t)sy * 1920 * 4, *b = a + 1920 * 4; for (int x = 0; x < W; x++) { int sx = x / 2 * 3 + (x & 1), wx0 = x & 1 ? 1 : 2, wx1 = 3 - wx0; for (int k = 0; k < 3; k++) o[(y * W + x) * 3 + k] = (u8)(((a[sx * 4 + k] * wx0 + a[sx * 4 + 4 + k] * wx1) * wy0 + (b[sx * 4 + k] * wx0 + b[sx * 4 + 4 + k] * wx1) * wy1 + 4) / 9); } });
    }
    void shot(const Take& T, bool slow, float s, float w, float a, bool over) {
        G.frame(TF, 1920, 1080); G.ui.text(70, 122, T.name, 58, Game::chalk(.95f)); if (over) { char b[64]; const Best& q = G.lastBest; if (q.skips) snprintf(b, sizeof b, "%d skip%s, %.0f m", q.skips, q.skips == 1 ? "" : "s", q.dist); else snprintf(b, sizeof b, "no skips"); G.ui.text(72, 184, b, 30, Game::chalk(.95f)); } else if (slow) G.ui.text(72, 184, "slow motion", 24, Game::chalk(.8f));
        if (slow) { G.ui.text(76, 290, "S", 50, Game::chalk(.25f + .75f * s)); G.ui.text(146, 290, "W", 50, Game::chalk(.25f + .75f * w)); G.ui.text(230, 290, "A", 50, Game::chalk(.25f + .75f * a)); }
        strcpy(R.shotPath, "*"); R.draw(TF, &G.rings); size_t n = (size_t)1920 * 1080 * 4; copy.resize(n + 16); const __m128i* q = (const __m128i*)R.readback.p; for (size_t i = 0; i < n / 16; i++) _mm_storeu_si128((__m128i*)(copy.data() + i * 16), _mm_stream_load_si128((__m128i*)q + i)); half(copy.data(), rgb_.data()); mp.frame(rgb_); while (mp.samples * mp.fps < mp.frames * Audio::RATE) { A.mix(snd); mp.sound(snd, Audio::N); }
    }
    // Exactly the same steps are taken with and without pictures, so a throw that was tried out comes again
    int play(const Take& T, bool draw) {
        begin(T); const Shape& hs = WD.shape[G.handShape]; Person pr; pr.pace = T.pace; pr.sloppy = T.sloppy; pr.shaky = T.shaky; pr.body = T.body; pr.seed = T.seed; pr.slot = T.slot; std::vector<MouseEv> ev = personThrows(pr, hs.mass, hs.radius); struct { double back = -1, backEnd = -1, step = -1, turn = -1; } fb; double end = 0; for (MouseEv& e : ev) { e.t += 1; if (e.btn & 2) end = e.t; (e.key == 1 ? fb.back : e.key == -1 ? fb.backEnd : e.key == 2 ? fb.step : e.key == 3 ? fb.turn : e.t) = e.t; } const double down = ev[0].t;
        size_t at = 0; double c = down - .5; float after = 0; bool thrown = false; for (int i = 0; i < 60 * 40; i++) {
            bool slow = c > down - .05 && c < end + .30; float dt = 1 / 60.f * (slow ? .22f : 1); c += dt; while (at < ev.size() && ev[at].t <= c) G.in.ev.push_back(ev[at++]); G.in.now = c; G.update(dt); G.in.next(); thrown |= !G.fly.empty(); bool over = c > end + .35 && (!thrown || G.watch < 0 || G.watchFor > 0);
            if (over) { if (!draw || !thrown) break; after += dt; } if (draw) { auto lit = [&](double t0) { return t0 >= 0 && c >= t0 && c < t0 + .14 ? 1.f : 0.f; }; shot(T, slow, c >= fb.back && c < fb.backEnd ? 1.f : 0.f, lit(fb.step), lit(fb.turn), over); if (after > 2.4f) break; } }
        G.in.now = 0; return thrown ? G.lastBest.skips : -1;
    }
    void run(bool swings) {   // swings: four ways to swing the arm instead of four people
        double t0 = now(); G.setWind(1); beasts = L; clean = G.rings; loose = WD.loose; rgb_.resize(W * H * 3); A.reset();
        Take T[4] = { { "bad", .45f, 1, .9f, 1.6f, 1, 0, 0, 0, 0 }, { "normal", 1.0f, .5f, .1f, .5f, 6, 0, 0, 0, 0 }, { "good", 1.2f, .22f, 0, .2f, 9, 0, 0, 0, 0 }, { "perfect", 1.2f, 0, 0, 0, 99, 1, 0, 0, 0 } };
        const Take S[4] = { { "sidearm", 1.2f, .22f, 0, .2f, 7, 0, 0, 0, 0, 0 }, { "three-quarter", 1.2f, .22f, 0, .2f, 6, 0, 0, 0, 0, .5f }, { "overhand", 1.2f, .22f, 0, .2f, 2, 0, 0, 0, 0, 1 }, { "underhand", 1.2f, .22f, 0, .2f, 5, 0, 0, 0, 0, -1 } };
        // the stone that does best with a perfect throw is used for all four
        static const int K[3] = { 1, 5, 0 }; int best = -1; Take P = T[3]; for (int k : K) for (int n = 0; n < World::EACH; n++) { Take q = T[3]; q.kind = k; q.n = n; q.skips = play(q, false); if (q.skips > best) { best = q.skips; P = q; } } T[3] = P; if (swings) for (int i = 0; i < 4; i++) T[i] = S[i];
        for (int i = 0; i < (swings ? 4 : 3); i++) { int near_ = 999; std::string l; Take b = T[i]; for (u32 s = 1; s <= 14; s++) { Take q = T[i]; q.kind = P.kind; q.n = P.n; q.seed = s; q.skips = play(q, false); l += " " + std::to_string(q.skips); int d = q.skips < 0 ? 900 : abs(q.skips - T[i].aim); if (d < near_) { near_ = d; b = q; } } T[i] = b; LOG("film: %s, 14 tries:%s", b.name, l.c_str()); }
        for (Take& q : T) LOG("film: %s: %s, seed %u, %d skips", q.name, KIND[q.kind].name, q.seed, q.skips); LOG("film: looked for throws for %.0f s", now() - t0);
        std::string s = g_dir + (swings ? "test_results\\swings.mp4" : "test_results\\throws.mp4"); wchar_t w[MAX_PATH]; MultiByteToWideChar(CP_ACP, 0, s.c_str(), -1, w, MAX_PATH); A.reset(); A.volume = .9f; A.peak = 0; if (!mp.open(w, W, H, 60, 3000000)) return;
        for (Take& q : T) { G.set.sleeve = swings ? (int)(&q - T) : 0; LONGLONG f0 = mp.frames; int n = play(q, true); LOG("film: %s in the film: %d skips, %.1f s%s", q.name, n, (mp.frames - f0) / 60., n == q.skips ? "" : " PROBLEM: not the throw that was chosen"); } mp.close(); mp.look(w); LOG("film: sound peak %.2f, made in %.0f s", A.peak, now() - t0);
    }
};
