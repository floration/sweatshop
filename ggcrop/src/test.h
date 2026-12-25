// Developer self test (ggcrop.exe --test): no visible window, no sound. Results in test_results\.
// Makes a video whose frames carry their own number, cuts it, and reads the numbers back out of the cuts.
#pragma once
#include <mfreadwrite.h>
#include <codecapi.h>
#include <strmif.h>

static FILE* tlog; static int tfail;
static void say(const char* f, ...) { va_list a; va_start(a, f); vfprintf(tlog, f, a); va_end(a); fputc('\n', tlog); fflush(tlog); }
static void check(bool ok, const char* f, ...) { fputs(ok ? "  ok    " : "  FAIL  ", tlog); if (!ok) tfail++; va_list a; va_start(a, f); vfprintf(tlog, f, a); va_end(a); fputc('\n', tlog); fflush(tlog); }

static void savePng(const char* path, const uint32_t* px, int w, int h) {
    Out z; z.u8(0x78); z.u8(1); Bytes raw; for (int y = 0; y < h; y++) { raw.push_back(0); for (int x = 0; x < w; x++) { uint32_t c = px[(size_t)y * w + x]; raw.push_back(c >> 16); raw.push_back(c >> 8); raw.push_back(c); } }
    for (size_t i = 0; i < raw.size(); i += 65535) { size_t n = std::min<size_t>(65535, raw.size() - i); z.u8(i + n == raw.size()); z.u8(n); z.u8(n >> 8); z.u8(~n); z.u8(~n >> 8); z.put(&raw[i], n); }
    uint32_t a = 1, b = 0; for (uint8_t c : raw) { a = (a + c) % 65521; b = (b + a) % 65521; } z.u32(b << 16 | a);
    static uint32_t T[256]; if (!T[1]) for (uint32_t i = 0; i < 256; i++) { uint32_t c = i; for (int k = 0; k < 8; k++) c = c & 1 ? 0xEDB88320 ^ c >> 1 : c >> 1; T[i] = c; }
    Out o; static const uint8_t sig[] = { 137,80,78,71,13,10,26,10 }; o.put(sig, 8);
    auto chunk = [&](const char* t, const Bytes& d) { o.u32((uint32_t)d.size()); size_t s = o.b.size(); o.put(t, 4); o.put(d); uint32_t c = ~0u; for (size_t i = s; i < o.b.size(); i++) c = T[(c ^ o.b[i]) & 255] ^ c >> 8; o.u32(~c); };
    Out hd; hd.u32(w); hd.u32(h); hd.u8(8); hd.u8(2); hd.zero(3); chunk("IHDR", hd.b); chunk("IDAT", z.b); chunk("IEND", {});
    if (FILE* f = fopen(path, "wb")) { fwrite(o.b.data(), 1, o.b.size(), f); fclose(f); }
}

enum { TN = 200 };
// 200 frames at 29.97, a key frame every 60, B-frames, and a short beep at every 20th frame
// grain adds moving noise, for files that are heavy
static bool makeClip(const wchar_t* path, bool frag, int TN = ::TN, int TW = 640, int TH = 360, int rate = 1500000, bool grain = false) {
    Ref<IMFAttributes> at; MFCreateAttributes(at.out(), 2); at->SetGUID(MF_TRANSCODE_CONTAINERTYPE, frag ? MFTranscodeContainerType_FMPEG4 : MFTranscodeContainerType_MPEG4); at->SetUINT32(MF_SINK_WRITER_DISABLE_THROTTLING, 1);
    Ref<IMFSinkWriter> w; if (FAILED(MFCreateSinkWriterFromURL(path, 0, at.p, w.out()))) return false;
    Ref<IMFMediaType> o, i, ao, ai; DWORD vs, as;
    MFCreateMediaType(o.out()); o->SetGUID(MF_MT_MAJOR_TYPE, MFMediaType_Video); o->SetGUID(MF_MT_SUBTYPE, MFVideoFormat_H264); o->SetUINT32(MF_MT_AVG_BITRATE, rate); o->SetUINT32(MF_MT_INTERLACE_MODE, 2); o->SetUINT32(MF_MT_MPEG2_PROFILE, 100);
    MFSetAttributeSize(o.p, MF_MT_FRAME_SIZE, TW, TH); MFSetAttributeRatio(o.p, MF_MT_FRAME_RATE, 30000, 1001); MFSetAttributeRatio(o.p, MF_MT_PIXEL_ASPECT_RATIO, 1, 1);
    MFCreateMediaType(i.out()); i->SetGUID(MF_MT_MAJOR_TYPE, MFMediaType_Video); i->SetGUID(MF_MT_SUBTYPE, MFVideoFormat_NV12); i->SetUINT32(MF_MT_INTERLACE_MODE, 2); i->SetUINT32(MF_MT_DEFAULT_STRIDE, TW);
    MFSetAttributeSize(i.p, MF_MT_FRAME_SIZE, TW, TH); MFSetAttributeRatio(i.p, MF_MT_FRAME_RATE, 30000, 1001); MFSetAttributeRatio(i.p, MF_MT_PIXEL_ASPECT_RATIO, 1, 1);
    MFCreateMediaType(ao.out()); ao->SetGUID(MF_MT_MAJOR_TYPE, MFMediaType_Audio); ao->SetGUID(MF_MT_SUBTYPE, MFAudioFormat_AAC); ao->SetUINT32(MF_MT_AUDIO_BITS_PER_SAMPLE, 16); ao->SetUINT32(MF_MT_AUDIO_SAMPLES_PER_SECOND, 48000); ao->SetUINT32(MF_MT_AUDIO_NUM_CHANNELS, 2); ao->SetUINT32(MF_MT_AUDIO_AVG_BYTES_PER_SECOND, 20000);
    MFCreateMediaType(ai.out()); ai->SetGUID(MF_MT_MAJOR_TYPE, MFMediaType_Audio); ai->SetGUID(MF_MT_SUBTYPE, MFAudioFormat_PCM); ai->SetUINT32(MF_MT_AUDIO_BITS_PER_SAMPLE, 16); ai->SetUINT32(MF_MT_AUDIO_SAMPLES_PER_SECOND, 48000); ai->SetUINT32(MF_MT_AUDIO_NUM_CHANNELS, 2); ai->SetUINT32(MF_MT_AUDIO_BLOCK_ALIGNMENT, 4); ai->SetUINT32(MF_MT_AUDIO_AVG_BYTES_PER_SECOND, 192000);
    Ref<IMFAttributes> enc; MFCreateAttributes(enc.out(), 2); enc->SetUINT32(CODECAPI_AVEncMPVGOPSize, 60); enc->SetUINT32(CODECAPI_AVEncMPVDefaultBPictureCount, 2);
    if (FAILED(w->AddStream(o.p, &vs)) || FAILED(w->AddStream(ao.p, &as)) || FAILED(w->SetInputMediaType(vs, i.p, enc.p)) || FAILED(w->SetInputMediaType(as, ai.p, 0)) || FAILED(w->BeginWriting())) return false;
    auto send = [&](DWORD st, const void* d, DWORD n, int64_t t, int64_t dur) { Ref<IMFMediaBuffer> b; Ref<IMFSample> s; BYTE* p; MFCreateMemoryBuffer(n, b.out()); b->Lock(&p, 0, 0); memcpy(p, d, n); b->Unlock(); b->SetCurrentLength(n); MFCreateSample(s.out()); s->AddBuffer(b.p); s->SetSampleTime(t); s->SetSampleDuration(dur); return SUCCEEDED(w->WriteSample(st, s.p)); };
    std::vector<uint8_t> f(TW * TH * 3 / 2); std::vector<int16_t> a; int64_t apos = 0; double fd = 1001 / 30000.;
    for (int n = 0; n < TN; n++) {
        for (int y = 0; y < TH; y++) for (int x = 0; x < TW; x++) f[y * TW + x] = y < TH * 2 / 9 ? ((n >> x * 8 / TW & 1) ? 220 : 30) : (uint8_t)(60 + ((x + n * 4) / 32 + y / 32 & 1) * 90 + (grain ? (((x + n * 7) * 7919u ^ (y + n * 3) * 104729u) * 2654435761u >> 28) : 0));
        std::fill(f.begin() + TW * TH, f.end(), 128);
        if (!send(vs, f.data(), (DWORD)f.size(), llround(n * fd * 1e7), llround(fd * 1e7))) return false;
        int64_t to = llround((n + 1) * fd * 48000); a.clear();
        for (; apos < to; apos++) { double t = apos / 48000., in = fmod(t, 20 * fd); int16_t v = in < 0.02 ? (int16_t)(20000 * sin(t * 6283.2 * 2)) : 0; a.push_back(v); a.push_back(v); }
        if (!send(as, a.data(), (DWORD)a.size() * 2, (apos - (int64_t)a.size() / 2) * 10000000 / 48000, (int64_t)a.size() / 2 * 10000000 / 48000)) return false;
    }
    return SUCCEEDED(w->Finalize());
}

static int readNumber(const Pic& p) { int n = 0; for (int i = 0; i < 8; i++) if ((p.px[(size_t)(p.h / 9) * p.w + (i * 2 + 1) * p.w / 16] >> 8 & 255) > 125) n |= 1 << i; return n; }

// decodes the shown frames from the start, returns their numbers
static std::vector<int> numbers(const Movie& m, bool gpu, int* total = 0) {
    std::vector<int> r; VideoDec d(m); if (!d.open(gpu)) { say("  (decoder would not open, gpu %d)", gpu); return r; }
    int b = m.vt().vis0; d.next = keyFor(m.vt(), b); int all = 0;
    for (int guard = 0; guard < 1000000; guard++) {
        Ref<IMFSample> s; int k, g = d.step(s, k); if (g == 2 || g < 0) break; if (g != 1) continue; all++;
        if (k < b || k >= b + m.frames()) continue;
        Pic p; if (samplePic(s.p, d.d.type.p, 320, 180, 0, p)) r.push_back(readNumber(p));
    }
    if (total) *total = all; return r;
}
static std::vector<double> beeps(const Movie& m) {
    std::vector<double> r; if (m.a < 0) return r; AudioDec d(m); if (!d.open()) { say("  (no audio decoder)"); return r; }
    d.seek(0); std::vector<float> f(960); d.read(0, 1, f.data()); int n = (int)(m.timeOf(m.frames()) * d.rate); double quiet = 1;
    for (int p = 0; p + 48 < n; p += 48) { d.read(p, 48, f.data()); float mx = 0; for (int i = 0; i < 96; i++) mx = std::max(mx, fabsf(f[i])); if (mx > .3f) { if (quiet > .1) r.push_back((double)p / d.rate); quiet = 0; } else quiet += 48. / d.rate; }
    return r;
}
// what Windows' own mp4 reader makes of the file: first and last shown time, number of the first picture
static void windowsView(const wchar_t* p, int S, int n) {
    Ref<IMFSourceReader> r; if (FAILED(MFCreateSourceReaderFromURL(p, 0, r.out()))) { check(false, "Windows opens it"); return; }
    Ref<IMFMediaType> t; MFCreateMediaType(t.out()); t->SetGUID(MF_MT_MAJOR_TYPE, MFMediaType_Video); t->SetGUID(MF_MT_SUBTYPE, MFVideoFormat_NV12); r->SetCurrentMediaType((DWORD)MF_SOURCE_READER_FIRST_VIDEO_STREAM, 0, t.p);
    int c = 0, first = -1; double t0 = 0; for (;;) { DWORD fl; LONGLONG tm; Ref<IMFSample> s; if (FAILED(r->ReadSample((DWORD)MF_SOURCE_READER_FIRST_VIDEO_STREAM, 0, 0, &fl, &tm, s.out())) || (fl & MF_SOURCE_READERF_ENDOFSTREAM)) break; if (!s) continue; if (!c++) { Ref<IMFMediaType> ty; r->GetCurrentMediaType((DWORD)MF_SOURCE_READER_FIRST_VIDEO_STREAM, ty.out()); Pic pc; if (samplePic(s.p, ty.p, 320, 180, 0, pc)) first = readNumber(pc); t0 = tm * 1e-7; } }
    say("  info  Windows' own reader: %d frames, first is number %d at %.3f s (cut: %d frames from %d)", c, first, t0, n, S);
}

static bool sameBytes(const Movie& a, const Movie& b, int S) {
    const Track& x = a.vt(), & y = b.vt(); int k = keyFor(x, x.vis0 + S);
    for (size_t i = 0; i < y.s.size(); i++) { const Sample& p = x.s[k + i], & q = y.s[i]; if (p.size != q.size) return false; Bytes c(p.size), d(p.size); if (!a.f.read(p.off, c.data(), p.size) || !b.f.read(q.off, d.data(), p.size) || c != d) return false; }
    return true;
}

// a small mkv made from the mp4: millisecond times, simple blocks
static void makeMkv(const Movie& m, const wchar_t* path) {
    Out o; auto el = [&](Out& d, uint32_t id, const Bytes& b) { for (int i = 3; i >= 0; i--) if (id >> (i * 8)) d.u8(id >> (i * 8)); d.u8(0x10 | (uint32_t)b.size() >> 24); d.u8((uint32_t)b.size() >> 16); d.u8((uint32_t)b.size() >> 8); d.u8((uint32_t)b.size()); d.put(b); };
    auto un = [&](Out& d, uint32_t id, uint32_t v) { Out x; x.u32(v); el(d, id, x.b); }; auto st = [&](Out& d, uint32_t id, const char* s) { el(d, id, Bytes(s, s + strlen(s))); };
    Out h; st(h, 0x4282, "matroska"); el(o, 0x1A45DFA3, h.b); o.u32(0x18538067); o.u8(1); for (int i = 0; i < 7; i++) o.u8(255);
    const Track& v = m.vt(), & a = m.tracks[m.a]; Out tr, t1, t2, vi, au;
    un(t1, 0xD7, 1); un(t1, 0x83, 1); st(t1, 0x86, "V_MPEG4/ISO/AVC"); el(t1, 0x63A2, v.extra); un(t1, 0x23E383, 33366667); un(vi, 0xB0, v.width); un(vi, 0xBA, v.height); el(t1, 0xE0, vi.b); el(tr, 0xAE, t1.b);
    un(t2, 0xD7, 2); un(t2, 0x83, 2); st(t2, 0x86, "A_AAC"); el(t2, 0x63A2, a.extra); Out rt; rt.u32(0x473B8000); el(au, 0xB5, rt.b); un(au, 0x9F, 2); el(t2, 0xE1, au.b); el(tr, 0xAE, t2.b); el(o, 0x1654AE6B, tr.b);
    size_t i = 0, j = 0; int64_t cl = -100000;
    while (i < v.s.size() || j < a.s.size()) {
        bool vv = j >= a.s.size() || (i < v.s.size() && v.sec(v.s[i].dts) <= a.sec(a.s[j].dts)); const Sample& s = vv ? v.s[i++] : a.s[j++]; int64_t ms = llround((vv ? v.sec(s.pts) : a.sec(s.pts)) * 1000); if (ms < 0) ms = 0;
        if (ms - cl > 2000 || ms < cl - 1000) { cl = ms; o.u32(0x1F43B675); o.u8(1); for (int k = 0; k < 7; k++) o.u8(255); un(o, 0xE7, (uint32_t)cl); }
        Out b; b.u8(vv ? 0x81 : 0x82); b.u16((uint32_t)(ms - cl) & 0xffff); b.u8(s.key ? 0x80 : 0); Bytes d(s.size); m.f.read(s.off, d.data(), s.size); b.put(d); el(o, 0xA3, b.b);
    }
    if (FILE* f = _wfopen(path, L"wb")) { fwrite(o.b.data(), 1, o.b.size(), f); fclose(f); }
}

static void cutTest(const wchar_t* src, bool numbered) {
    say("%ls", src); Movie m; if (!openMovie(m, src)) { check(false, "opens: %ls", m.err.c_str()); return; }
    int N = m.frames(), nk = 0, reord = 0; for (auto& s : m.vt().s) { nk += s.key; reord += s.pts != s.dts; }
    say("  info  %d frames, %.3f s, %d key frames, %d reordered, %d tracks, first %.4f s", N, m.timeOf(N), nk, reord, (int)m.tracks.size(), m.timeOf(0));
    std::vector<int> all; if (numbered) { check(N == TN, "has %d frames", N); int bad = 0; for (int i = 0; i < N; i++) if (fabs(m.timeOf(i) - m.timeOf(0) - i * 1001 / 30000.) > .0006) bad++; check(!bad, "frame times (%d off)", bad); all = numbers(m, false); bad = (int)all.size() != N; for (int i = 0; i < (int)all.size(); i++) bad += all[i] != i; check(!bad, "reads its own numbers (%d)", (int)all.size()); }
    int cuts[][2] = { { 0, N - 1 }, { N / 4 + 3, N / 2 + 7 }, { N * 3 / 5, N * 3 / 5 }, { N / 3, N - 1 }, { 0, N / 7 }, { N / 2 + 1, N / 2 + 2 }, { N - 1, N - 1 } };
    for (auto& c : cuts) {
        int S = c[0], E = c[1], n = E - S + 1; const wchar_t* op = L"test_results\\cut.mp4"; DeleteFileW(op);
        std::atomic<int> pm{ 0 }; std::atomic<bool> cn{ false }; std::wstring err; if (!exportCut(m, S, E, op, pm, cn, err)) { check(false, "export %d-%d: %ls", S, E, err.c_str()); continue; }
        Movie k; if (!openMovie(k, op)) { check(false, "reopen %d-%d: %ls", S, E, k.err.c_str()); continue; }
        double want = m.timeOf(E + 1 >= N ? N : E + 1) - m.timeOf(S), got = k.timeOf(k.frames());
        check(k.frames() == n && fabs(want - got) < .0011 && fabs(k.timeOf(0)) < .0011, "cut %d-%d: %d frames, %.4f s (want %d, %.4f)", S, E, k.frames(), got, n, want);
        check(sameBytes(m, k, S), "  picture data is byte for byte the source");
        if (m.a >= 0 && k.a >= 0) { const Track& a = k.tracks[k.a]; double e = a.sec(std::min(a.endPts, a.s.back().pts + a.s.back().dur)); say("  info    sound until %.4f s of %.4f", e, got); }
        if (numbered) {
            for (int gpu = 0; gpu < 2; gpu++) { auto v = numbers(k, gpu); bool ok = (int)v.size() == n; for (int i = 0; ok && i < n; i++) ok = v[i] == S + i; check(ok, "  shows frames %d to %d (%s, %d decoded)", v.empty() ? -1 : v[0], v.empty() ? -1 : v.back(), gpu ? "gpu" : "cpu", (int)v.size()); }
            auto b0 = beeps(m), b = beeps(k); double off = 0; int cnt = 0; for (double t : b) { double best = 9; for (double u : b0) best = std::min(best, fabs(u - m.timeOf(S) - t)); if (t > .025) { off = std::max(off, best); cnt++; } }
            check(off < .004, "  sound in place (%d beeps, worst %.1f ms)", cnt, off * 1000); windowsView(op, S, n);
        }
    }
    DeleteFileW(L"test_results\\cut.mp4");
}

// a page that lets a browser say which frames it shows at the start and end of three cuts (build.bat runs it in Edge)
static void webPage() {
    std::string h = "<body><script>const L=[],num=v=>{const c=document.createElement('canvas');c.width=640;c.height=360;const g=c.getContext('2d');g.drawImage(v,0,0,640,360);let n=0;for(let i=0;i<8;i++)if(g.getImageData(i*80+40,40,1,1).data[1]>125)n|=1<<i;return n};"
        "const seek=(v,t)=>new Promise(r=>{v.onseeked=()=>setTimeout(r,200);v.currentTime=t});"
        "async function go(name,b){const v=document.createElement('video');v.muted=true;v.preload='auto';document.body.append(v);document.title='loading '+name;await new Promise((r,e)=>{v.onloadeddata=r;v.onerror=()=>e(v.error.message);v.src='data:video/mp4;base64,'+b});"
        "const f=num(v);await seek(v,0.01);const a=num(v);await seek(v,0.51);const m=num(v);await seek(v,v.duration-0.01);const z=num(v);return `RESULT ${name}: ${v.duration.toFixed(3)} s, opens on ${f}, at 0.01 s ${a}, at 0.51 s ${m}, last ${z}`}\n";
    struct { const wchar_t* s; const char* n; int a, b; } c[] = { { L"test_results\\clip.mp4", "mp4 cut 53-107", 53, 107 }, { L"test_results\\clip.mkv", "mkv cut 70-130", 70, 130 }, { L"test_results\\frag.mp4", "fragmented cut 119-150", 119, 150 }, { L"test_results\\fit_web.mp4", "discord 70-130", 0, -1 } };
    std::string run = "(async()=>{";
    for (auto& k : c) {
        Movie m; if (!openMovie(m, k.s)) continue; std::atomic<int> p{ 0 }; std::atomic<bool> x{ false }; std::wstring e; const wchar_t* o = L"test_results\\web.mp4"; DeleteFileW(o); if (k.b < 0) o = k.s; else if (!exportCut(m, k.a, k.b, o, p, x, e)) continue;
        InFile f; f.open(o); Bytes d((size_t)f.size); f.read(0, d.data(), d.size()); std::string b; static const char* A = "ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz0123456789+/";
        for (size_t i = 0; i < d.size(); i += 3) { uint32_t v = d[i] << 16 | (i + 1 < d.size() ? d[i + 1] << 8 : 0) | (i + 2 < d.size() ? d[i + 2] : 0); b += A[v >> 18]; b += A[v >> 12 & 63]; b += i + 1 < d.size() ? A[v >> 6 & 63] : '='; b += i + 2 < d.size() ? A[v & 63] : '='; }
        run += "try{L.push(await go('" + std::string(k.n) + "','" + b + "'))}catch(e){L.push('RESULT error '+e)}\n";
    }
    h += run + "L.forEach(x=>console.log(x));console.log('RESULT done')})()</script>";
    if (FILE* f = fopen("test_results\\web.html", "wb")) { fwrite(h.data(), 1, h.size(), f); fclose(f); }
}

// average picture difference between the source and an encoded cut, in dB (40 = hard to see, 30 = visible)
static double likeness(const Movie& a, int S, int step, const Movie& b) {
    VideoDec x(a), y(b); if (!x.open(false) || !y.open(false)) return 0; double w, h; shownSize(b.vt(), w, h); int W = (int)w, H = (int)h, n = 0; double sum = 0;
    x.next = keyFor(a.vt(), a.vt().vis0 + S); y.next = 0; Pic p, q; Ref<IMFSample> s; int rx = -1, k = 0;
    for (int i = 0; i < b.frames(); i++) {
        int g; while ((g = y.step(s, k)) != 1 || k < b.vt().vis0 + i) if (g == 2 || g < 0) return n ? sum / n : 0; bool use = i % 5 == 0; if (use) samplePic(s.p, y.d.type.p, W, H, 0, q);
        while (rx < a.vt().vis0 + S + i * step) { g = x.step(s, k); if (g == 1) rx = k; if (g == 2 || g < 0) return n ? sum / n : 0; }
        if (!use) continue; samplePic(s.p, x.d.type.p, W, H, turns(a.vt()), p);
        double e = 0; for (size_t j = 0; j < p.px.size(); j++) for (int c = 0; c < 24; c += 8) { int d = (int)(p.px[j] >> c & 255) - (int)(q.px[j] >> c & 255); e += d * d; }
        e /= p.px.size() * 3; sum += e > 1e-3 ? 10 * log10(65025 / e) : 78; n++;
    }
    return n ? sum / n : 0;
}
static bool fitTest(const wchar_t* src, int S, int E, int64_t limit, bool numbered, bool copy, int turn = 0, const wchar_t* keep = 0) {
    Movie m; if (!openMovie(m, src)) { check(false, "opens %ls", src); return false; } if (E < 0) E = m.frames() - 1;
    if (turn) { Out o; o.u32(0); o.u32(0x10000); o.u32(0); o.u32(0xffff0000); o.zero(16); o.u32(0x40000000); memcpy(m.tracks[m.v].matrix, o.b.data(), 36); }
    const wchar_t* op = keep ? keep : L"test_results\\fit.mp4"; DeleteFileW(op); std::atomic<int> pm{ 0 }, ps{ 0 }; std::atomic<bool> cn{ false }; std::wstring err; FitInfo f; DWORD t = GetTickCount();
    bool ok = exportFit(m, S, E, op, limit, pm, ps, cn, err, f, copy); double took = (GetTickCount() - t) / 1000.; say("  passes %s", f.log.c_str());
    if (!ok) { check(false, "%ls %d-%d under %lld: %ls", src, S, E, limit, err.c_str()); return false; }
    int64_t size = fileSize(op); Movie k; ok = openMovie(k, op); double want = m.timeOf(E + 1 >= m.frames() ? m.frames() : E + 1) - m.timeOf(S);
    check(ok && size > 0 && size <= limit && size == f.size, "%ls %d-%d: %lld of %lld bytes (%.1f%%), %d pass(es), %.1f s, %s", src, S, E, size, limit, size * 100. / limit, f.passes, took, f.copied ? "copied" : "encoded"); if (!ok) return false;
    double w, h; shownSize(k.vt(), w, h); int st = f.copied ? 1 : f.plan.step, n = (E - S) / st + 1; double len = k.timeOf(k.frames());
    say("  info    %.0fx%.0f, %.1f fps, picture %lld kbit/s (cap %lld), sound %d kbit/s, likeness %.1f dB", w, h, k.frames() / len, f.plan.rate / 1000, f.plan.cap / 1000, f.plan.audio / 1000, likeness(m, S, st, k));
    check(k.frames() == n && fabs(len - want) < .002 && fabs(k.timeOf(0)) < .002, "  %d frames of %d, %.3f s of %.3f", k.frames(), n, len, want);
    if (m.a >= 0) { check(k.a >= 0, "  has sound"); }
    if (numbered) { auto v = numbers(k, false); bool all = (int)v.size() == n; for (int i = 0; all && i < n; i++) all = v[i] == ((S + i * st) & 255); if (!all) { auto src_ = numbers(m, false); std::string l; int c = 0; for (int i = 0; i < (int)v.size(); i++) if (v[i] != ((S + i * st) & 255) && c++ < 12) l += " " + std::to_string((S + i * st) & 255) + "=" + std::to_string(v[i]) + "(source " + std::to_string(src_[S + i * st]) + ")"; say("  wrong: %d%s", c, l.c_str()); }
        check(all, "  starts on %d, ends on %d", v.empty() ? -1 : v[0], v.empty() ? -1 : v.back());
        auto b0 = beeps(m), b = beeps(k); double off = 0; int c = 0; for (double q : b) { double best = 9; for (double u : b0) best = std::min(best, fabs(u - m.timeOf(S) - q)); if (q > .025) { off = std::max(off, best); c++; } } check(off < .005 && (c || want < .7), "  sound in place (%d beeps, worst %.1f ms)", c, off * 1000); }
    if (!keep) DeleteFileW(op); return true;
}
static void discordTest(const wchar_t* clip, const wchar_t* mkv) {
    say("discord");
    fitTest(clip, 53, 170, 300000, true, false); fitTest(clip, 0, -1, 170000, true, false);
    fitTest(L"..\\murk\\test_results\\murk_gameplay.mp4", 33, -1, 2000000, false, false); fitTest(L"..\\logo\\intro\\ggsoft-vhs.mp4", 10, 400, 1500000, false, false);
    fitTest(mkv, 70, 130, kDiscordLimit, true, true, 0, L"test_results\\fit_web.mp4");
    fitTest(clip, 60, 130, kDiscordLimit, true, true);
    fitTest(clip, 20, 90, 400000, false, false, 1);
    { Movie m; openMovie(m, clip); std::atomic<int> a{ 0 }, b{ 0 }; std::atomic<bool> c{ false }; std::wstring e; FitInfo f; bool no = !exportFit(m, 0, 199, L"test_results\\no.mp4", 100000, a, b, c, e, f) && GetFileAttributesW(L"test_results\\no.mp4") == INVALID_FILE_ATTRIBUTES; check(no, "refuses the impossible: %ls", e.c_str());
      c = true; no = !exportFit(m, 0, 199, L"test_results\\no.mp4", 300000, a, b, c, e, f, false) && GetFileAttributesW(L"test_results\\no.mp4") == INVALID_FILE_ATTRIBUTES; check(no, "cancels: %ls", e.c_str()); }
    const wchar_t* big = L"test_results\\big.mp4"; bool made = makeClip(big, false, 900, 1920, 1080, 24000000, true); check(made, "made a heavy clip, %lld bytes", fileSize(big));
    fitTest(big, 7, -1, kDiscordLimit, true, true); fitTest(big, 7, 400, kDiscordLimit, true, true);
    DeleteFileW(big);
}

static void pump(App& a, int ms, bool untilPic) {
    DWORD t = GetTickCount(); MSG m;
    while ((int)(GetTickCount() - t) < ms) { while (PeekMessageW(&m, 0, 0, 0, PM_REMOVE)) DispatchMessageW(&m); if (untilPic && !a.busyLoad && !a.saving && a.pl) { auto p = a.pl->pic(); if (p && p->idx == a.cur && a.pl->viewW == p->w) return; } Sleep(2); }
}
static void shot(App& a, const char* p) { a.render(); savePng(p, a.bits, a.W, a.H); }

static int selfTest() {
    CreateDirectoryW(L"test_results", 0); tlog = fopen("test_results\\test.log", "w"); if (!tlog) return 2;
    const wchar_t* clip = L"test_results\\clip.mp4", * frag = L"test_results\\frag.mp4", * mkv = L"test_results\\clip.mkv";
    check(makeClip(clip, false), "made the clip"); check(makeClip(frag, true), "made the fragmented clip");
    { Movie m; if (openMovie(m, clip) && m.a >= 0) makeMkv(m, mkv); }
    char part[8] = ""; if (FILE* f = fopen("obj\\autotest", "r")) { fscanf(f, "%7s", part); fclose(f); }     // "discord" leaves the plain cuts out
    bool cuts = strcmp(part, "discord") != 0;
    if (cuts) { cutTest(clip, true); cutTest(frag, true); cutTest(mkv, true); }
    const wchar_t* real[] = { L"..\\general\\breakdance\\breakdance.mp4", L"..\\logo\\intro\\ggsoft-vhs.mp4", L"..\\murk\\test_results\\murk_gameplay.mp4", L"..\\duel\\shots\\duel_zap.mp4" };
    for (auto r : real) if (cuts && GetFileAttributesW(r) != INVALID_FILE_ATTRIBUTES) cutTest(r, false);
    discordTest(clip, mkv);
    { Movie m; bool no = !openMovie(m, L"build.bat"); check(no, "refuses a file that is no video: %ls", m.err.c_str()); }
    webPage();

    say("window");
    static App a; a.mute = true; if (!a.create(false)) return 2;
    shot(a, "test_results\\empty.png");
    a.open(clip); pump(a, 8000, true); check(a.m && a.pl && !a.pl->dead && a.pl->pic(), "loads and shows a picture (gpu %d)", a.pl ? a.pl->hw : 0);
    if (a.m && a.pl) {
        int bad = 0, seq[] = { 100, 99, 98, 97, 60, 59, 0, 199, 198, 150, 3, 119, 120, 121, 61 }; DWORD t = GetTickCount();
        for (int f : seq) { a.go(f, 0); pump(a, 4000, true); auto p = a.pl->pic(); int n = p ? readNumber(*p) : -1; if (n != f) { bad++; say("  wanted %d, shows %d", f, n); } }
        check(!bad, "shows the exact frame when jumping around (%d ms per jump)", (int)(GetTickCount() - t) / 15);
        int y = (a.rLine.top + a.rLine.bottom) / 2; auto at = [&](int x) { return MAKELPARAM(x, y); };
        SendMessageW(a.wnd, WM_LBUTTONDOWN, 0, at(a.xOf(0) - 2)); SendMessageW(a.wnd, WM_MOUSEMOVE, 0, at(a.xOf(47))); SendMessageW(a.wnd, WM_LBUTTONUP, 0, 0);
        SendMessageW(a.wnd, WM_LBUTTONDOWN, 0, at(a.xOf(200) + 2)); SendMessageW(a.wnd, WM_MOUSEMOVE, 0, at(a.xOf(131))); SendMessageW(a.wnd, WM_LBUTTONUP, 0, 0);
        check(a.S == 47 && a.E == 130 && a.cur == 130, "dragging the handles (%d to %d)", a.S, a.E);
        SendMessageW(a.wnd, WM_KEYDOWN, VK_LEFT, 0); check(a.E == 129, "arrow key nudges the handle (%d)", a.E);
        pump(a, 3000, true); shot(a, "test_results\\main.png");
        a.go(90, 0); SendMessageW(a.wnd, WM_KEYDOWN, VK_SPACE, 0); LARGE_INTEGER q0, q1, qf; QueryPerformanceCounter(&q0); bool was = a.pl->playing; int seen = 0, lastIdx = -1; DWORD t0 = GetTickCount(); MSG mm;
        while (a.pl->playing && GetTickCount() - t0 < 6000) { while (PeekMessageW(&mm, 0, 0, 0, PM_REMOVE)) DispatchMessageW(&mm); auto p = a.pl->pic(); if (p && p->idx != lastIdx) { lastIdx = p->idx; seen++; } Sleep(1); }
        QueryPerformanceCounter(&q1); QueryPerformanceFrequency(&qf); double sec = (double)(q1.QuadPart - q0.QuadPart) / qf.QuadPart;
        check(was && a.cur == 129 && fabs(sec - 40 * 1001 / 30000.) < .15 && seen >= 34, "plays to the end mark (%.2f s, %d of 40 frames drawn)", sec, seen);
        a.zoom(.1, a.xOf(130)); pump(a, 200, false); a.go(129, 2); pump(a, 2000, true); shot(a, "test_results\\zoom.png");
        DeleteFileW(L"test_results\\clip_cut.mp4"); SendMessageW(a.wnd, WM_KEYDOWN, VK_RETURN, 0); pump(a, 300, false); pump(a, 5000, true);
        { Movie k; bool ok = openMovie(k, L"test_results\\clip_cut.mp4"); check(ok && k.frames() == 83, "exports next to the source (%d frames)", k.frames()); } shot(a, "test_results\\saved.png"); DeleteFileW(L"test_results\\clip_cut.mp4");
        DeleteFileW(L"test_results\\clip_discord.mp4"); a.limit = 230000; LPARAM on = MAKELPARAM((a.rDiscord.left + a.rDiscord.right) / 2, a.rDiscord.top + 5); SendMessageW(a.wnd, WM_LBUTTONDOWN, 0, on);
        for (int i = 0; i < 400 && a.saving && a.permille < 400; i++) pump(a, 5, false); shot(a, "test_results\\encoding.png"); pump(a, 60000, true);
        { Movie k; bool ok = openMovie(k, L"test_results\\clip_discord.mp4"); check(ok && k.frames() == 83 && fileSize(L"test_results\\clip_discord.mp4") <= a.limit, "the Discord button (%d frames, %ls)", k.frames(), a.note.c_str()); } shot(a, "test_results\\discord.png"); DeleteFileW(L"test_results\\clip_discord.mp4");
        SetWindowPos(a.wnd, 0, 0, 0, 700, 500, SWP_NOMOVE | SWP_NOZORDER | SWP_NOACTIVATE); pump(a, 3000, true); shot(a, "test_results\\small.png");
        for (auto r : real) if (GetFileAttributesW(r) != INVALID_FILE_ATTRIBUTES) { a.open(r); pump(a, 15000, true); check(a.m && a.pl && !a.pl->dead && a.pl->pic(), "previews %ls (gpu %d)", r, a.pl ? a.pl->hw : 0); }
        shot(a, "test_results\\real.png");
        a.open(L"build.bat"); pump(a, 500, false); shot(a, "test_results\\error.png");
    }
    DestroyWindow(a.wnd);
    say(tfail ? "%d FAILED" : "ALL OK", tfail); fclose(tlog); return tfail ? 1 : 0;
}
