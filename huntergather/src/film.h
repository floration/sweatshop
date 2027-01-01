// film.h - a short film of the desert with the game's own walking, doors and sounds: build.bat makes it when there is a file film.req. It goes to
// test_results\desert.mp4, with a few sheets of its pictures (film_*.png) next to it. The game's exe stays as it is. The encoders are the ones that come with
// Windows (Media Foundation).
#pragma once
#include "tests.h"
// render.h took these two words away from Windows, whose own headers still need them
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
#include <smmintrin.h>

namespace film { using namespace dsl;
struct Mp4 {
    IMFSinkWriter* w = 0; DWORD vs = 0, as = 0; int W = 0, H = 0, fps = 60; LONGLONG frames = 0, samples = 0; HRESULT hr = S_OK; HMODULE plat = 0, rw = 0; std::vector<u8> nv;
    template<class F> static F get(HMODULE m, const char* n) { return (F)(void*)GetProcAddress(m, n); }
    HRESULT type(IMFMediaType** t, GUID major, GUID sub) { HRESULT h = get<HRESULT(WINAPI*)(IMFMediaType**)>(plat, "MFCreateMediaType")(t); if (SUCCEEDED(h)) { (*t)->SetGUID(MF_MT_MAJOR_TYPE, major); (*t)->SetGUID(MF_MT_SUBTYPE, sub); } return h; }
    void ok(HRESULT h, const char* what) { if (FAILED(h) && SUCCEEDED(hr)) { hr = h; LOG("BAD  film: %s failed, %08lx", what, (unsigned long)h); } }
    bool open(const wchar_t* path, int w_, int h_, int fps_, int bits) {
        CoInitializeEx(0, COINIT_MULTITHREADED); plat = LoadLibraryA("mfplat.dll"); rw = LoadLibraryA("mfreadwrite.dll"); if (!plat || !rw) { LOG("BAD  film: this Windows has no Media Foundation"); return false; } ok(get<HRESULT(WINAPI*)(ULONG, DWORD)>(plat, "MFStartup")(MF_VERSION, 0), "MFStartup"); if (FAILED(hr)) return false;
        W = w_; H = h_; fps = fps_; nv.resize(W * H * 3 / 2); ok(get<HRESULT(WINAPI*)(LPCWSTR, IMFByteStream*, IMFAttributes*, IMFSinkWriter**)>(rw, "MFCreateSinkWriterFromURL")(path, 0, 0, &w), "sink writer"); if (!w) return false; IMFMediaType *o = 0, *i = 0; IMFAttributes* e = 0;
        auto video = [&](IMFMediaType* t) { t->SetUINT64(MF_MT_FRAME_SIZE, ((UINT64)W << 32) | H); t->SetUINT64(MF_MT_FRAME_RATE, ((UINT64)fps << 32) | 1); t->SetUINT64(MF_MT_PIXEL_ASPECT_RATIO, (1ull << 32) | 1); t->SetUINT32(MF_MT_INTERLACE_MODE, MFVideoInterlace_Progressive); t->SetUINT32(MF_MT_YUV_MATRIX, MFVideoTransferMatrix_BT709); t->SetUINT32(MF_MT_VIDEO_PRIMARIES, MFVideoPrimaries_BT709); t->SetUINT32(MF_MT_TRANSFER_FUNCTION, MFVideoTransFunc_709); t->SetUINT32(MF_MT_VIDEO_NOMINAL_RANGE, MFNominalRange_16_235); };
        type(&o, MFMediaType_Video, MFVideoFormat_H264); video(o); o->SetUINT32(MF_MT_AVG_BITRATE, bits); o->SetUINT32(MF_MT_MPEG2_PROFILE, eAVEncH264VProfile_High); ok(w->AddStream(o, &vs), "video stream");
        type(&i, MFMediaType_Video, MFVideoFormat_NV12); video(i); i->SetUINT32(MF_MT_DEFAULT_STRIDE, W); get<HRESULT(WINAPI*)(IMFAttributes**, UINT32)>(plat, "MFCreateAttributes")(&e, 6); e->SetUINT32(CODECAPI_AVEncCommonRateControlMode, eAVEncCommonRateControlMode_PeakConstrainedVBR); e->SetUINT32(CODECAPI_AVEncCommonMeanBitRate, bits); e->SetUINT32(CODECAPI_AVEncCommonMaxBitRate, bits * 5 / 2); e->SetUINT32(CODECAPI_AVEncCommonQualityVsSpeed, 100); e->SetUINT32(CODECAPI_AVEncMPVGOPSize, fps * 4); e->SetUINT32(CODECAPI_AVEncMPVDefaultBPictureCount, 2); HRESULT h = w->SetInputMediaType(vs, i, e); if (FAILED(h)) { LOG("film: plain encoder settings (%08lx)", (unsigned long)h); h = w->SetInputMediaType(vs, i, 0); } ok(h, "video input"); o->Release(); i->Release(); e->Release();
        auto sound_ = [&](IMFMediaType* t) { t->SetUINT32(MF_MT_AUDIO_BITS_PER_SAMPLE, 16); t->SetUINT32(MF_MT_AUDIO_SAMPLES_PER_SECOND, Audio::RATE); t->SetUINT32(MF_MT_AUDIO_NUM_CHANNELS, 2); };
        type(&o, MFMediaType_Audio, MFAudioFormat_AAC); sound_(o); o->SetUINT32(MF_MT_AUDIO_AVG_BYTES_PER_SECOND, 16000); ok(w->AddStream(o, &as), "sound stream"); type(&i, MFMediaType_Audio, MFAudioFormat_PCM); sound_(i); i->SetUINT32(MF_MT_AUDIO_BLOCK_ALIGNMENT, 4); i->SetUINT32(MF_MT_AUDIO_AVG_BYTES_PER_SECOND, Audio::RATE * 4); ok(w->SetInputMediaType(as, i, 0), "sound input"); o->Release(); i->Release(); ok(w->BeginWriting(), "begin"); return SUCCEEDED(hr);
    }
    void put(DWORD stream, const void* p, DWORD n, LONGLONG at, LONGLONG len_) { if (FAILED(hr)) return; IMFMediaBuffer* b = 0; IMFSample* s = 0; BYTE* d = 0; ok(get<HRESULT(WINAPI*)(DWORD, IMFMediaBuffer**)>(plat, "MFCreateMemoryBuffer")(n, &b), "buffer"); ok(get<HRESULT(WINAPI*)(IMFSample**)>(plat, "MFCreateSample")(&s), "sample"); if (FAILED(hr)) return; b->Lock(&d, 0, 0); memcpy(d, p, n); b->Unlock(); b->SetCurrentLength(n); s->AddBuffer(b); s->SetSampleTime(at); s->SetSampleDuration(len_); ok(w->WriteSample(stream, s), "write"); s->Release(); b->Release(); }
    void frame(const u8* px, float k) {   // 4 bytes a pixel, to NV12 with the BT.709 numbers. k: how bright, for fading
        for (int y = 0; y < H; y++) for (int x = 0; x < W; x++) { const u8* c = px + (y * W + x) * 4; nv[y * W + x] = (u8)(16.5f + k * (0.18259f * c[0] + 0.61423f * c[1] + 0.06201f * c[2])); }
        for (int y = 0; y < H / 2; y++) for (int x = 0; x < W / 2; x++) { float r = 0, g = 0, b = 0; for (int j = 0; j < 4; j++) { const u8* c = px + ((y * 2 + (j >> 1)) * W + x * 2 + (j & 1)) * 4; r += c[0]; g += c[1]; b += c[2]; } r *= 0.25f * k; g *= 0.25f * k; b *= 0.25f * k; u8* q = &nv[(H + y) * W + x * 2]; q[0] = (u8)(128.5f - 0.10064f * r - 0.33857f * g + 0.43922f * b); q[1] = (u8)(128.5f + 0.43922f * r - 0.39894f * g - 0.04027f * b); }
        const LONGLONG a = frames * 10000000 / fps, e = (frames + 1) * 10000000 / fps; put(vs, nv.data(), (DWORD)nv.size(), a, e - a); frames++;
    }
    void sound(const short* s, int n) { const LONGLONG a = samples * 10000000 / Audio::RATE, e = (samples + n) * 10000000 / Audio::RATE; put(as, s, n * 4, a, e - a); samples += n; }
    void close() { if (w) { ok(w->Finalize(), "finalize"); w->Release(); w = 0; } }
    // plays the finished file back: how long it is, and one picture a second as it comes out of the decoder, nine on a sheet
    void look(const wchar_t* path) {
        IMFSourceReader* r = 0; IMFAttributes* e = 0; get<HRESULT(WINAPI*)(IMFAttributes**, UINT32)>(plat, "MFCreateAttributes")(&e, 1); e->SetUINT32(MF_SOURCE_READER_ENABLE_VIDEO_PROCESSING, TRUE); ok(get<HRESULT(WINAPI*)(LPCWSTR, IMFAttributes*, IMFSourceReader**)>(rw, "MFCreateSourceReaderFromURL")(path, e, &r), "reading it back"); if (!r) return; IMFMediaType* t = 0; type(&t, MFMediaType_Video, MFVideoFormat_RGB32); ok(r->SetCurrentMediaType((DWORD)MF_SOURCE_READER_FIRST_VIDEO_STREAM, 0, t), "decoder"); t->Release();
        const int w3 = W / 3, h3 = H / 3; std::vector<u8> sheet((size_t)W * H * 4, 0); int n = 0, on = 0, no = 0; LONGLONG last = 0; auto save = [&]() { char p[80]; snprintf(p, sizeof p, "test_results\\film_%02d.png", no++); Renderer::writePng(p, sheet.data(), W, H); std::fill(sheet.begin(), sheet.end(), (u8)0); on = 0; };
        for (;;) { DWORD fl = 0; LONGLONG at = 0; IMFSample* s = 0; if (FAILED(r->ReadSample((DWORD)MF_SOURCE_READER_FIRST_VIDEO_STREAM, 0, 0, &fl, &at, &s))) { LOG("BAD  film: decoding"); break; }
            if (s) { last = at; if (n % fps == fps / 2) { IMFMediaBuffer* b = 0; BYTE* d = 0; DWORD l = 0; s->ConvertToContiguousBuffer(&b); b->Lock(&d, 0, &l); if (l >= (DWORD)(W * H * 4)) for (int y = 0; y < h3; y++) for (int x = 0; x < w3; x++) { u8* o = &sheet[((size_t)(on / 3 * h3 + y) * W + on % 3 * w3 + x) * 4]; for (int c = 0; c < 3; c++) { int q = 0; for (int j = 0; j < 9; j++) q += d[((y * 3 + j / 3) * W + x * 3 + j % 3) * 4 + 2 - c]; o[c] = (u8)(q / 9); } } if (n / fps % 20 == 4) { std::vector<u8> one(d, d + W * H * 4); for (int i = 0; i < W * H; i++) std::swap(one[i * 4], one[i * 4 + 2]); char p[80]; snprintf(p, sizeof p, "test_results\\film_full_%02d.png", n / fps); Renderer::writePng(p, one.data(), W, H); } /* a few in full size, to see what the encoder does to them */ b->Unlock(); b->Release(); if (++on == 9) save(); } n++; s->Release(); } if (fl & MF_SOURCE_READERF_ENDOFSTREAM) break; }
        if (on) save(); r->Release(); e->Release(); LOG("%s film read back: %d pictures of %d, %.1f s", n == (int)frames ? "ok  " : "BAD ", n, (int)frames, last * 1e-7);
    }
};

struct Way { vec3 p; float wait; };      // where to go, and how long to stand there
struct Eye { vec3 from, at; float lens; bool clear = true; };      // clear: goes up when land is in the way of what it looks at
struct Film {
    Renderer& R; Game& G; Audio& A; Mp4 mp; FrameDesc fd; std::vector<__m128i> copy; short snd[Audio::N * 2]; vec3 mid = { 0, 0, 0 }; float lift = 0, head = 0, stay = 0, clock_ = 0; std::vector<Way> way; size_t at = 0; vec3 watch = { 0, 0, 0 }; bool watching = false; int peak = 0; double loud = 0, heard = 0;
    Film(Renderer& r, Game& g, Audio& a) : R(r), G(g), A(a) {}
    float gy(float x, float z) const { return G.P->ground(x, z); }
    vec3 W(int k, float x, float z, float up = 0) const { const float ax = PO[k].x + x, az = PO[k].z + z + Z0; return V(ax, gy(ax, az) + up, az); }
    vec3 T(float x, float y, float z) const { return mPt(G.tombM, V(x, y, z)); }
    void begin(float hour, vec3 p, std::vector<Way> w) {
        when(G, 1, hour); G.A = 0; way = w; at = 0; stay = 0; watching = false; dsPut(G, p, w.empty() ? p + V(0, 0, 1) : w[0].p); head = G.yaw; G.freeCam = true; G.noHud = true; G.tilt = 0; G.stormNow = G.stormTo = 0; G.stormFor = 9999; run(G, 1.0f); for (int i = 0; i < Game::DEVILS; i++) { const float a = 1.1f + i * 1.9f, r = 75 + 12.0f * i; auto& q = G.devils[i]; q.p = G.pos + V(cosf(a) * r, 0, sinf(a) * r); q.p.y = gy(q.p.x, q.p.z); q.age = 9; q.life = 99; q.size = 1.3f; q.turn = 0; } mid = G.pos; lift = 0; clock_ = 0; G.A = &A;
    }
    // one sixtieth of a second of walking from place to place, with the same keys a player has
    void walk() {
        const float dt = 1 / 60.0f; In in; if (stay > 0) stay -= dt; else if (at < way.size()) { const vec3 d = Game::nearer(way[at].p, G.pos) - G.pos; if (hypotf(d.x, d.z) < 0.40f) { stay = way[at].wait; at++; } else { const float off = wrapAngle(angOf(d) - head); head = wrapAngle(head + clampf(off, -7 * dt, 7 * dt)); in = dsGo(G, head); } }
        G.update(in, dt); clock_ += dt; if (!in.my) { if (watching) G.yaw = wrapAngle(G.yaw + wrapAngle(angOf(watch - G.pos) - G.yaw) * (1 - expf(-5 * dt))); head = G.yaw; } mid = mid + (G.pos - mid) * (1 - expf(-9 * dt)); G.toasts.clear();
    }
    void picture(Eye e, float bright) {
        // nothing of the land between the eye and what it looks at
        float need = 0; if (e.clear) for (int i = 0; i < 20; i++) { const vec3 p = e.from + (e.at - e.from) * (i / 20.0f); need = tmax(need, (gy(p.x, p.z) + 0.9f * (1 - i / 20.0f) + 0.15f - p.y) / (1 - i / 20.0f)); } lift += (need - lift) * (need > lift ? 0.12f : 0.03f); e.from.y = tmax(e.from.y + lift, gy(e.from.x, e.from.z) + 0.45f);
        const float sh = G.rumble() * 0.020f; G.camP = e.from + V(sinf(clock_ * 57), sinf(clock_ * 71 + 1), sinf(clock_ * 63 + 2)) * sh; G.aimAt(e.at + V(sinf(clock_ * 49 + 3), sinf(clock_ * 67), 0) * sh); G.lens = e.lens; G.focusNow = len(e.at - e.from); G.freeCam = true; In in; in.px = in.py = -50; G.render(fd, in, R.font, R.W, R.H); fd.peep = 0; /* no holes in what stands in front of somebody */ strcpy(R.shotPath, "*"); R.draw(fd);
        const size_t n = (size_t)R.W * R.H / 4; copy.resize(n); const __m128i* q = (const __m128i*)R.readback.p; for (size_t i = 0; i < n; i++) _mm_storeu_si128(&copy[i], _mm_stream_load_si128((__m128i*)q + i)); mp.frame((const u8*)copy.data(), bright); while (mp.samples * mp.fps < mp.frames * Audio::RATE) { A.mixInto(snd); for (short s : snd) { peak = tmax(peak, abs((int)s)); loud += (double)s * s; } heard += Audio::N * 2; mp.sound(snd, Audio::N); }
    }
    // films until the time is up or the end is reached. cam: seconds, and 0 to 1 over the whole scene
    template<class C, class E> void roll(const char* name, float secs, bool in_, bool out_, C cam, E end) {
        const LONGLONG f0 = mp.frames; const int n = (int)(secs * 60); int i = 0; for (; i < n && !end(); i++) { walk(); float b = 1; if (in_) b = tmin(b, smooth(0, 0.35f, i / 60.0f)); if (out_) b = tmin(b, smooth(0, 0.35f, (n - 1 - i) / 60.0f)); picture(cam(i / 60.0f, smooth(0, 1, i / (float)n)), b); } LOG("film: %s, %.1f s, stands at %.1f %.1f %.1f, place %d of %d", name, (mp.frames - f0) / 60.0f, G.pos.x, G.pos.y, G.pos.z - Z0, (int)at, (int)way.size()); LOG("film:      sound: peak %.2f, on average %.3f", peak / 32767.0, sqrt(loud / tmax(heard, 1.0)) / 32767); peak = 0; loud = heard = 0;
    }
    static vec3 orbit(vec3 at, float yaw, float pitch, float dist) { return at + V(sinf(yaw) * cosf(pitch), sinf(pitch), cosf(yaw) * cosf(pitch)) * dist; }
    // a straight way of so many meters up one side of a dune and down the other. slide: down the steep side, otherwise nowhere too steep
    bool over(u32 seed, float length_, bool slide, vec3* a, vec3* b) {
        float best = 0; u32 s = seed; for (int n = 0; n < 30000; n++) { const float x = -380 + 760 * rnd01(s), z = -380 + 760 * rnd01(s), w = 6.2832f * rnd01(s); const vec3 d = dirOf(w); bool good = true; for (int k = 0; k < POIS && good; k++) good = gap(x, z, k) > PO[k].r1 + 25; if (!good || fabsf(x) > 350 || fabsf(z) > 350) continue;
            float top = -99, low0 = gy(x, z + Z0), lowE = gy(x + d.x * length_, z + d.z * length_ + Z0), where = 0, steepUp = 0, steepDn = 0; for (float q = 0; q <= length_; q += 1) { const float h = gy(x + d.x * q, z + d.z * q + Z0); if (h > top) { top = h; where = q; } } for (float q = 0; q <= length_; q += 1) { float st; G.downhill(V(x + d.x * q, 0, z + d.z * q + Z0), &st); (q < where ? steepUp : steepDn) = tmax(q < where ? steepUp : steepDn, st); }
            if (where < length_ * 0.40f || where > length_ * 0.68f || steepUp > 0.44f || (slide ? steepDn < 0.68f : steepDn > 0.47f)) continue; const float v = tmin(top - low0, top - lowE); if (v > best) { best = v; *a = V(x, low0, z + Z0); *b = V(x + d.x * length_, lowE, z + d.z * length_ + Z0); } }
        LOG("film: a dune to walk over, %.1f m high, at %.0f %.0f", best, a->x, a->z - Z0); return best > 2;
    }
    void make() {
        fresh(G); beAt(G, P_DESERT); G.breaks = false; G.items.clear(); G.bugs.clear(); G.played = 100; G.populate(); A.silent(); const wchar_t* path = L"test_results\\desert.mp4"; if (!mp.open(path, R.W, R.H, 60, 1650000)) return; const auto never = [] { return false; }; const vec3 up = V(0, 1, 0); vec3 a, b;
        if (over(11, 40, false, &a, &b)) { const vec3 d = norm(V(b.x - a.x, 0, b.z - a.z)), side = V(d.z, 0, -d.x); begin(17.2f, a, { { b, 0 } }); roll("over a dune", 9.0f, true, true, [&](float, float u) { return Eye{ mid + side * lerpf(9.0f, 7.0f, u) - d * lerpf(-4.0f, 4.5f, u) + up * lerpf(2.2f, 3.4f, u), mid + up * 1.1f, 0.40f }; }, never); }
        begin(16, W(DIAL, 7.5f, 10), { { W(DIAL, 1.3f, 2.4f), 0 } }); watch = W(DIAL, 0, 0); watching = true; roll("the sundial", 7.0f, true, true, [&](float, float u) { const vec3 m = W(DIAL, 0, 0, 0.6f); return Eye{ orbit(m, lerpf(1.25f, 0.25f, u), lerpf(0.30f, 0.62f, u), lerpf(14, 9.5f, u)), m, 0.40f }; }, never);
        { const float c = cosf(FOSSIL_YAW), s = sinf(FOSSIL_YAW); auto F = [&](float x, float z, float y = 0) { return W(FOSSIL, x * c + z * s, -x * s + z * c, y); }; begin(16.8f, F(0.5f, 17), { { F(0, 9), 0 }, { F(0, -12), 0 } }); roll("the fossil", 8.0f, true, true, [&](float, float u) { return Eye{ F(lerpf(15, 10, u), lerpf(24, 2, u)) + up * lerpf(5.5f, 3.0f, u), lerpf3(F(0, 2, 2.6f), mid + up * 1.6f, 0.45f + 0.3f * u), 0.44f }; }, never); }
        if (over(77, 36, true, &a, &b)) { const vec3 d = norm(V(b.x - a.x, 0, b.z - a.z)), side = V(d.z, 0, -d.x); begin(9.0f, a, { { b, 0 } }); roll("up a dune and sliding down", 9.0f, true, true, [&](float, float u) { return Eye{ mid - d * lerpf(8.5f, 6.5f, u) + side * lerpf(-2, 5, u) + up * lerpf(3.0f, 4.6f, u), mid + d * 2.5f + up * 1.0f, 0.42f }; }, never); }
        { const float c = cosf(RAMP), s = sinf(RAMP); begin(15.5f, W(CRATER, 76 * c, 76 * s), { { W(CRATER, 40 * c, 40 * s), 0 } }); roll("the sinkhole", 9.0f, true, true, [&](float, float u) { const vec3 d = V(-c, 0, -s), e = V(d.z, 0, -d.x); return Eye{ mid - d * lerpf(7, 11, u) + e * lerpf(0, 4, u) + up * lerpf(3.0f, 9.0f, u), lerpf3(mid + up, W(CRATER, 0, 0, 6), lerpf(0.10f, 0.40f, u)), 0.50f, false }; }, never); }
        begin(16.5f, W(FACE, 7, 19), { { W(FACE, -6.5f, 11.0f), 0 } }); watch = W(FACE, 0, 0); watching = true; roll("the head", 8.5f, true, true, [&](float, float u) { const vec3 m = W(FACE, 0, 0, 3.0f); return Eye{ orbit(m, lerpf(0.60f, -0.14f, u), lerpf(0.12f, 0.18f, u), lerpf(33, 25, u)), m, 0.42f }; }, never);
        { const float w = oasisWay().a; begin(10, W(OASIS, 29 * cosf(w), 29 * sinf(w)), { { W(OASIS, 10.6f * cosf(w - 0.25f), 9.6f * sinf(w - 0.25f)), 0 } }); watch = W(OASIS, 0, 0); watching = true; roll("the oasis", 9.0f, true, true, [&](float, float u) { vec3 m = W(OASIS, 0, 0); m.y = 1; m = lerpf3(m, mid + up, 0.60f * u); return Eye{ orbit(m, lerpf(-1.75f, -1.20f, u), lerpf(0.58f, 0.24f, u), lerpf(48, 15, u)), m, 0.44f }; }, never); }
        // the tomb: three plates in the right order, then the door
        { const int code[3] = { 5, 2, 7 }; for (int i = 0; i < 3; i++) G.dsCode[i] = code[i]; G.tombOpen = G.tombTaken = false; G.tombK = G.eyeT = 0; G.resetPlates(); begin(15.5f, T(0.3f, 0, 17), { { T(0, 0, 11.5f), 0 }, { G.plateAt[5], 0.45f }, { G.plateAt[2], 0.45f }, { G.plateAt[7], 0 } }); for (int i = 0; i < 3; i++) G.dsCode[i] = code[i]; watch = G.tombM.t; watching = true;
          roll("the code", 16, true, false, [&](float, float u) { return Eye{ T(lerpf(5.5f, 4.0f, u), lerpf(6.4f, 5.4f, u), lerpf(20.0f, 18.0f, u)), T(0, 0.9f, 6.5f), 0.42f }; }, [&] { return G.tombOpen; }); if (!G.tombOpen) LOG("BAD  film: the code was wrong");
          roll("the eye", 1.9f, false, false, [&](float, float u) { return Eye{ T(lerpf(2.2f, 1.5f, u), lerpf(2.6f, 2.2f, u), 11.0f), T(0, 0, 8), 0.40f }; }, never); lift = 0;
          roll("the door", 9, false, false, [&](float, float u) { return Eye{ T(lerpf(3.4f, 2.0f, u), lerpf(1.5f, 1.9f, u), lerpf(16.5f, 12.8f, u)), T(-0.3f, 2.0f, 0), 0.42f }; }, [&] { return G.tombK >= 1; }); if (G.tombK < 1) LOG("BAD  film: the door is not open");
          way = { { T(0, 0, 9.5f), 0 }, { T(0, 0, 3), 0 }, { T(-0.50f, 0, -2.9f), 0 } }; at = 0; stay = 0.3f; watch = T(0, 0, -5); roll("inside", 7.0f, false, true, [&](float, float) { const vec3 p = G.inTombOf(mid); const float k = smooth(1, -2.9f, p.z); return Eye{ T(lerpf(0.9f, 0.50f, smooth(12, 2, p.z)), 2.0f - 0.25f * k, p.z + 4.2f - 1.5f * k), T(0.05f * k, 1.15f - 0.1f * k, lerpf(p.z - 3, -5, k)), 0.42f }; }, never); }
        mp.close(); mp.look(path); G.A = 0; A.ok = false; if (FILE* f = fopen("test_results\\desert.mp4", "rb")) { fseek(f, 0, SEEK_END); LOG("film: %.1f s, %ld bytes", mp.frames / 60.0f, ftell(f)); fclose(f); }
    }
    static vec3 lerpf3(vec3 a, vec3 b, float t) { return a + (b - a) * t; }
};
static void run_(Renderer& R, Game& G, Audio& A) { static Film F(R, G, A); F.make(); }
}
