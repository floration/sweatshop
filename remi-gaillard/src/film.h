// film.h - with the word film in obj\autotest: a virtual player on the sticks shoots at the man with the book, and the result is written to
// test_results\shooting_him.mp4, sound included. The video and audio encoders are the ones that come with Windows (Media Foundation).
#pragma once
#include "tests.h"
#if defined(__GNUC__) && !defined(__SSE4_1__)
#pragma GCC target("sse4.1")
#endif
#include <smmintrin.h>
#include <mfapi.h>
#include <mfidl.h>
#include <mfreadwrite.h>
#include <mferror.h>
#include <codecapi.h>

struct Mp4 {
    IMFSinkWriter* w = 0; DWORD vs = 0, as = 0; int W = 0, H = 0, fps = 30; LONGLONG frames = 0, samples = 0; HRESULT hr = S_OK; HMODULE plat = 0, rw = 0; std::vector<u8> nv;
    template<class F> static F get(HMODULE m, const char* n) { return (F)(void*)GetProcAddress(m, n); }
    HRESULT type(IMFMediaType** t, GUID major, GUID sub) { HRESULT h = get<HRESULT(WINAPI*)(IMFMediaType**)>(plat, "MFCreateMediaType")(t); if (SUCCEEDED(h)) { (*t)->SetGUID(MF_MT_MAJOR_TYPE, major); (*t)->SetGUID(MF_MT_SUBTYPE, sub); } return h; }
    void ok(HRESULT h, const char* what) { if (FAILED(h) && SUCCEEDED(hr)) { hr = h; LOG("film: %s failed, %08lx", what, (unsigned long)h); g_bad++; } }
    bool libs() { CoInitializeEx(0, COINIT_MULTITHREADED); plat = LoadLibraryA("mfplat.dll"); rw = LoadLibraryA("mfreadwrite.dll"); if (!plat || !rw) { LOG("film: this Windows has no Media Foundation"); return false; } ok(get<HRESULT(WINAPI*)(ULONG, DWORD)>(plat, "MFStartup")(MF_VERSION, 0), "MFStartup"); return SUCCEEDED(hr); }
    bool open(const wchar_t* path, int w_, int h_, int fps_, int bits) {
        if (!libs()) return false; W = w_; H = h_; fps = fps_; nv.resize(W * H * 3 / 2); ok(get<HRESULT(WINAPI*)(LPCWSTR, IMFByteStream*, IMFAttributes*, IMFSinkWriter**)>(rw, "MFCreateSinkWriterFromURL")(path, 0, 0, &w), "sink writer"); if (!w) return false; IMFMediaType *o = 0, *i = 0; IMFAttributes* e = 0;
        auto video = [&](IMFMediaType* t) { t->SetUINT64(MF_MT_FRAME_SIZE, ((UINT64)W << 32) | H); t->SetUINT64(MF_MT_FRAME_RATE, ((UINT64)fps << 32) | 1); t->SetUINT64(MF_MT_PIXEL_ASPECT_RATIO, (1ull << 32) | 1); t->SetUINT32(MF_MT_INTERLACE_MODE, MFVideoInterlace_Progressive); t->SetUINT32(MF_MT_YUV_MATRIX, MFVideoTransferMatrix_BT709); t->SetUINT32(MF_MT_VIDEO_PRIMARIES, MFVideoPrimaries_BT709); t->SetUINT32(MF_MT_TRANSFER_FUNCTION, MFVideoTransFunc_709); t->SetUINT32(MF_MT_VIDEO_NOMINAL_RANGE, MFNominalRange_16_235); };
        type(&o, MFMediaType_Video, MFVideoFormat_H264); video(o); o->SetUINT32(MF_MT_AVG_BITRATE, bits); o->SetUINT32(MF_MT_MPEG2_PROFILE, eAVEncH264VProfile_High); ok(w->AddStream(o, &vs), "video stream");
        type(&i, MFMediaType_Video, MFVideoFormat_NV12); video(i); i->SetUINT32(MF_MT_DEFAULT_STRIDE, W); get<HRESULT(WINAPI*)(IMFAttributes**, UINT32)>(plat, "MFCreateAttributes")(&e, 6); e->SetUINT32(CODECAPI_AVEncCommonRateControlMode, eAVEncCommonRateControlMode_PeakConstrainedVBR); e->SetUINT32(CODECAPI_AVEncCommonMeanBitRate, bits); e->SetUINT32(CODECAPI_AVEncCommonMaxBitRate, bits * 5 / 2); e->SetUINT32(CODECAPI_AVEncCommonQualityVsSpeed, 100); e->SetUINT32(CODECAPI_AVEncMPVGOPSize, fps * 4); e->SetUINT32(CODECAPI_AVEncMPVDefaultBPictureCount, 2); HRESULT h = w->SetInputMediaType(vs, i, e); if (FAILED(h)) { LOG("film: plain encoder settings (%08lx)", (unsigned long)h); h = w->SetInputMediaType(vs, i, 0); } ok(h, "video input"); o->Release(); i->Release(); e->Release();
        auto sound = [&](IMFMediaType* t) { t->SetUINT32(MF_MT_AUDIO_BITS_PER_SAMPLE, 16); t->SetUINT32(MF_MT_AUDIO_SAMPLES_PER_SECOND, Audio::RATE); t->SetUINT32(MF_MT_AUDIO_NUM_CHANNELS, 2); };
        type(&o, MFMediaType_Audio, MFAudioFormat_AAC); sound(o); o->SetUINT32(MF_MT_AUDIO_AVG_BYTES_PER_SECOND, 16000); ok(w->AddStream(o, &as), "sound stream"); type(&i, MFMediaType_Audio, MFAudioFormat_PCM); sound(i); i->SetUINT32(MF_MT_AUDIO_BLOCK_ALIGNMENT, 4); i->SetUINT32(MF_MT_AUDIO_AVG_BYTES_PER_SECOND, Audio::RATE * 4); ok(w->SetInputMediaType(as, i, 0), "sound input"); o->Release(); i->Release(); ok(w->BeginWriting(), "begin"); return SUCCEEDED(hr);
    }
    void put(DWORD stream, const void* p, DWORD n, LONGLONG at, LONGLONG len_) { if (FAILED(hr)) return; IMFMediaBuffer* b = 0; IMFSample* s = 0; BYTE* d = 0; ok(get<HRESULT(WINAPI*)(DWORD, IMFMediaBuffer**)>(plat, "MFCreateMemoryBuffer")(n, &b), "buffer"); ok(get<HRESULT(WINAPI*)(IMFSample**)>(plat, "MFCreateSample")(&s), "sample"); if (FAILED(hr)) return; b->Lock(&d, 0, 0); memcpy(d, p, n); b->Unlock(); b->SetCurrentLength(n); s->AddBuffer(b); s->SetSampleTime(at); s->SetSampleDuration(len_); ok(w->WriteSample(stream, s), "write"); s->Release(); b->Release(); }
    void frame(const std::vector<u8>& rgb) {      // 3 bytes a pixel, to NV12 with the BT.709 numbers
        for (int y = 0; y < H; y++) for (int x = 0; x < W; x++) { const u8* c = &rgb[(y * W + x) * 3]; nv[y * W + x] = (u8)(16.5f + 0.18259f * c[0] + 0.61423f * c[1] + 0.06201f * c[2]); }
        for (int y = 0; y < H / 2; y++) for (int x = 0; x < W / 2; x++) { float r = 0, g = 0, b = 0; for (int k = 0; k < 4; k++) { const u8* c = &rgb[((y * 2 + (k >> 1)) * W + x * 2 + (k & 1)) * 3]; r += c[0]; g += c[1]; b += c[2]; } r *= 0.25f; g *= 0.25f; b *= 0.25f; u8* q = &nv[(H + y) * W + x * 2]; q[0] = (u8)(128.5f - 0.10064f * r - 0.33857f * g + 0.43922f * b); q[1] = (u8)(128.5f + 0.43922f * r - 0.39894f * g - 0.04027f * b); }
        const LONGLONG a = frames * 10000000 / fps, e = (frames + 1) * 10000000 / fps; put(vs, nv.data(), (DWORD)nv.size(), a, e - a); frames++;
    }
    void sound(const short* s, int n) { const LONGLONG a = samples * 10000000 / Audio::RATE, e = (samples + n) * 10000000 / Audio::RATE; put(as, s, n * 4, a, e - a); samples += n; }
    void close() { if (w) { ok(w->Finalize(), "finalize"); w->Release(); w = 0; } }
    // plays the finished file back: how long it is, and some of its pictures as they come out of the decoder
    void look(const wchar_t* path, Renderer& R, const char* dir) {
        IMFSourceReader* r = 0; IMFAttributes* e = 0; get<HRESULT(WINAPI*)(IMFAttributes**, UINT32)>(plat, "MFCreateAttributes")(&e, 1); e->SetUINT32(MF_SOURCE_READER_ENABLE_VIDEO_PROCESSING, TRUE); ok(get<HRESULT(WINAPI*)(LPCWSTR, IMFAttributes*, IMFSourceReader**)>(rw, "MFCreateSourceReaderFromURL")(path, e, &r), "reading it back"); if (!r) return; IMFMediaType* t = 0; type(&t, MFMediaType_Video, MFVideoFormat_RGB32); ok(r->SetCurrentMediaType((DWORD)MF_SOURCE_READER_FIRST_VIDEO_STREAM, 0, t), "decoder"); t->Release();
        int n = 0; LONGLONG last = 0; for (;;) { DWORD fl = 0; LONGLONG at_ = 0; IMFSample* s = 0; if (FAILED(r->ReadSample((DWORD)MF_SOURCE_READER_FIRST_VIDEO_STREAM, 0, 0, &fl, &at_, &s))) { ok(E_FAIL, "decoding"); break; } if (s) { last = at_; if (n % 20 == 10) { IMFMediaBuffer* b = 0; BYTE* d = 0; DWORD l = 0; s->ConvertToContiguousBuffer(&b); b->Lock(&d, 0, &l); if (l >= (DWORD)(W * H * 4)) { for (int i = 0; i < W * H; i++) { R.readback.p[i * 4] = d[i * 4 + 2]; R.readback.p[i * 4 + 1] = d[i * 4 + 1]; R.readback.p[i * 4 + 2] = d[i * 4]; } char p[MAX_PATH]; snprintf(p, MAX_PATH, "%stest_results\\film_%03d.png", dir, n); R.writePng(p); } b->Unlock(); b->Release(); } n++; s->Release(); } if (fl & MF_SOURCE_READERF_ENDOFSTREAM) break; }
        r->Release(); e->Release(); check("the film has as many pictures as were made", n, (double)frames, (double)frames, ""); check("  seconds", last * 1e-7, 5, 90, "s");
    }
};

// one go at him: where it starts (seen from him, z is straight ahead of him), how it is played, what he has to say
struct Take { int lv; float x, z; int run, hold; float rt, aimX, aimY, yaw, high; int line; u32 seed; int struck, hit; };
struct Film {
    Renderer& R; Game& G; Audio& A; const char* dir; Mp4 mp; FrameDesc f; struct Four { u32 v[4]; }; std::vector<Four> copy; std::vector<float> sum; std::vector<u8> rgb;      // graphics memory is only quick to read in blocks
 short mix_[Audio::N * 2]; int s0 = 0, h0 = 0; Phys world[2]; Guy man[2]; bool have[2] = { false, false };      // both levels as they are at the start, so that every go begins the same
    Film(Renderer& r, Game& g, Audio& a, const char* d) : R(r), G(g), A(a), dir(d) {}
    void begin(const Take& T) {
        G.A = 0; G.pad = Pad(); const int was = G.level; if (have[T.lv]) { G.W = world[T.lv]; G.him = man[T.lv]; G.level = T.lv; } else { G.level = -1; G.enter(T.lv); world[T.lv] = G.W; man[T.lv] = G.him; have[T.lv] = true; } if (was != T.lv) G.newWorld = true; G.go(T.lv ? Game::firstOf(1) : 6); G.K = Feel(); G.K.wild = 0; clearBalls(G); G.lastFoot = 0; G.cool = G.power = G.pace = G.speedAmt = 0; G.wish = V(0, 0, 0); G.charging = G.soling = false; G.luck = 20261226; G.phase = G.bobT = 0; G.now = 0; G.aimX = G.aimY = 0; Guy& H = G.him; H.rs = T.seed; H.last[0] = H.last[1] = H.last[2] = -1; vec3 p = at(H.place, V(T.x, 0, T.z)); p.y = Yard::floorAt(G.W, V(p.x, 0.3f, p.z), 0.5f); G.pos = G.ppos = p; G.vel = V(0, 0, 0); G.yaw = G.pyaw = yawOf(flat(H.place.p - p)) + T.yaw; G.pitch = G.ppitch = -0.24f; G.standStill(); G.place(0, 0.8f); s0 = G.strikes; h0 = H.hits;
    }
    void tick(const Take& T, int k) {
        Pad p; p.on = true; const bool gone = G.strikes > s0; if (k >= 40 && !gone) { p.ly = 1; p.lb = T.rt > 0; } const int c = 40 + T.run; if (k >= c && k < c + Game::ticksFor(T.hold / 102.0f)) { p.rb = true; p.rx = T.aimX; p.ry = T.aimY; }
        G.tick(1 / 120.0f, p); G.pitch = damp(G.pitch, -0.24f, 20, 1 / 120.0f); if (gone) { const vec3 d = flat(G.him.place.p - G.pos); G.yaw += wrapAngle(yawOf(d) - G.yaw) * 0.03f; } G.label = 0;
    }
    // tries how high and which way until the ball hits him where it should, then which mood he is in until he says the right thing
    bool find(Take& T) {
        const float yaw0 = T.yaw; float best = 9; Take b = T; for (float ay = 0.1f; ay > -1.01f; ay -= 0.1f) for (int j = -5; j <= 5; j++) { Take t = T; t.aimY = ay; t.yaw = yaw0 + j * 0.025f; begin(t); int st = -1; for (int k = 0; k < 520; k++) { tick(t, k); if (st < 0 && G.strikes > s0) st = k; if (G.him.hits > h0) { const vec3 p = into(G.him.place, F(G.ball().p)); const float e = fabsf(p.y - T.high) + fabsf(p.x) * 0.7f + (k - st > 110 ? 1 : 0); if (st >= 0 && G.him.quips && e < best) { best = e; b = t; b.struck = st; b.hit = k; } break; } if (st >= 0 && k - st > 150) break; } }
        if (best > 0.6f) { LOG("film: no way found to hit him (%.2f)", best); g_bad++; return false; } T = b; bool said = false; for (u32 s = 1; s < 150 && !said; s++) { T.seed = s; begin(T); for (int k = 0; k <= T.hit; k++) tick(T, k); said = G.him.hits > h0 && G.him.line == T.line; } if (G.him.line < 0) { LOG("film: played again it does not hit him, aim %.2f %.2f, turned %.3f, struck at tick %d, hit him at %d", T.aimX, T.aimY, T.yaw, T.struck, T.hit); g_bad++; return false; } LOG("film: aim %.2f %.2f, turned %.3f, struck at tick %d, hits him at %d, %.2f m off, says \"%s\"", T.aimX, T.aimY, T.yaw, T.struck, T.hit, best, QUIPS[G.him.line].s); return true;
    }
    struct Cam { bool own; vec3 at0, eye0, at1, eye1; float fov; bool along = false; };      // along: runs beside the player, not fixed to the man
    void picture(const Cam& c, float al, float u) {
        if (G.newWorld) showLevel(R, G); G.render(f, al, R.uiW, R.uiH);
        if (!c.own) { const vec3 go = c.along ? mix(G.ppos, G.pos, al) - G.him.place.p : V(0, 0, 0), a = at(G.him.place, mix(c.at0, c.at1, u)) + go, e = at(G.him.place, mix(c.eye0, c.eye1, u)) + go; f.ui.clear(); f.cam = e; f.f = norm(a - e); f.r = norm(cross(f.f, V(0, 1, 0))); f.u = cross(f.r, f.f); f.lens.on = false; f.ty = tanf(c.fov * PI / 360); f.tx = f.ty * R.W / R.H;
            if (G.him.talking()) { Ui o; o.v = &f.ui; o.W = R.uiW; o.H = R.uiH; const char* s = QUIPS[G.him.line].s; const float w = (float)Ui::width(s), x = floorf((R.uiW - w) / 2), y = R.uiH - 40.0f; o.rect(x - 6, y - 5, w + 12, 19, C(0.05f, 0.06f, 0.08f, 0.72f)); o.text(x, y, s, C(0.96f, 0.96f, 0.93f)); } }
        strcpy(R.shotPath, "*"); R.draw(f);
    }
    // plays a take from tick a to tick b. speed: how fast at a given tick. Every picture is the average of a few moments, like the shutter of a camera
    template<class S> void shoot(const Take& T, int a, int b, const Cam& c, S speed) { roll(a, b, [&] { begin(T); }, [&](int k) { tick(T, k); }, [&](float al, float u) { picture(c, al, u); }, speed); }
    template<class B, class T_, class P, class S> void roll(int a, int b, B begin_, T_ tick_, P picture_, S speed) {
        begin_(); int k = 0; for (; k < a; k++) { if (k == a - 12) G.A = &A; tick_(k); } G.A = &A; const int N = 6; float acc = 0; const DWORD t0 = GetTickCount(); sum.resize(R.W * R.H * 3); rgb.resize(sum.size());
        while (k < b) {
            std::fill(sum.begin(), sum.end(), 0.0f); const float step = speed(k) * 120 / mp.fps; A.pace = speed(k);
            for (int i = 0; i < N; i++) { picture_(acc, smooth(0, 1, (k - a + acc) / (b - a))); { copy.resize(R.W * R.H / 4 + 1); const __m128i* q = (const __m128i*)R.readback.p; for (int j = 0; j < R.W * R.H / 4; j++) _mm_storeu_si128((__m128i*)&copy[j], _mm_stream_load_si128((__m128i*)q + j)); } const u8* p = (const u8*)copy.data(); for (size_t j = 0, n = (size_t)R.W * R.H; j < n; j++) for (int q = 0; q < 3; q++) { const float v = p[j * 4 + q]; sum[j * 3 + q] += v * v; } acc += step * 0.6f / N; while (acc >= 1) { tick_(k++); acc -= 1; } }
            acc += step * 0.4f; while (acc >= 1) { tick_(k++); acc -= 1; } for (size_t j = 0; j < rgb.size(); j++) rgb[j] = (u8)(sqrtf(sum[j] / N) + 0.5f); mp.frame(rgb); if (mp.frames % 30 == 0) LOG("  %d s of film, tick %d, %.1f s", (int)(mp.frames / 30), k, (GetTickCount() - t0) / 1000.0); while (mp.samples * mp.fps < mp.frames * Audio::RATE) { A.mixInto(mix_); mp.sound(mix_, Audio::N); }
        }
        G.A = 0; A.rollK = A.windK = 0; LOG("film: %.2f s, scene took %.1f s to make", mp.frames / (float)mp.fps, (GetTickCount() - t0) / 1000.0);
    }
    void run() {
        G.him.voice.make(); LOG("film: voice %s", G.him.voice.ready ? G.him.voice.who : "none"); A.silent(0.85f); std::wstring path; { std::string s = std::string(dir) + "test_results\\shooting_him.mp4"; wchar_t w[MAX_PATH]; MultiByteToWideChar(CP_ACP, 0, s.c_str(), -1, w, MAX_PATH); path = w; }
        Take t[3] = { { 0, 1.2f, 12.5f, 100, 50, 0, 0, 0, 0, 0.85f, 8, 1, 0, 0 }, { 1, 2.5f, 13.0f, 70, 55, 1, 0.8f, 0, 0.1f, 0.85f, 4, 1, 0, 0 }, { 0, -0.8f, 11.5f, 60, 75, 0, 0, 0, 0, 1.10f, 0, 1, 0, 0 } }; for (Take& k : t) if (!find(k)) return;
        if (!mp.open(path.c_str(), R.W, R.H, 30, 2500000)) return; const auto real = [](int) { return 1.0f; }; const Cam own = { true }; const vec3 body = V(0, 0.80f, 0.15f);
        auto slow = [&](const Take& T, float s) { return [&T, s](int k) { return k < T.hit - 14 ? 0.5f : k < T.hit + 30 ? s : lerpf(s, 1, smooth(T.hit + 30.0f, T.hit + 60.0f, (float)k)); }; };
        shoot(t[0], 24, t[0].hit + 250, own, real);
        shoot(t[0], t[0].hit - 26, t[0].hit + 110, { false, body, V(2.3f, 1.05f, 1.5f), body, V(1.7f, 1.0f, 1.8f), 42 }, slow(t[0], 0.16f));
        shoot(t[1], 30, t[1].hit + 230, own, real);
        shoot(t[1], t[1].hit - 26, t[1].hit + 110, { false, body, V(-2.2f, 0.9f, 1.7f), body, V(-1.6f, 0.9f, 2.0f), 42 }, slow(t[1], 0.16f));
        shoot(t[2], t[2].struck - 150, t[2].struck + 14, { false, V(0, 0.25f, -0.45f), V(1.9f, 0.55f, -1.1f), V(0, 0.25f, -0.55f), V(1.6f, 0.45f, -1.2f), 45, true }, real);
        shoot(t[2], t[2].hit - 16, t[2].hit + 260, { false, V(0, 1.0f, 0.1f), V(0.75f, 1.12f, 1.75f), V(0, 1.05f, 0.1f), V(0.30f, 1.15f, 1.55f), 40 }, slow(t[2], 0.12f));
        mp.close(); mp.look(path.c_str(), R, dir);
    }
};
