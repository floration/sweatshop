// Shows any frame of a movie as fast as it can, and plays its sound. Decoding happens on its own thread, the window only
// says which frame it wants and gets WM_PICTURE when there is something new to draw.
#pragma once
#include "decode.h"
#include <mmsystem.h>
#include <condition_variable>
#include <deque>
#include <thread>

enum { WM_PICTURE = WM_APP + 1, WM_LOADED, WM_SAVED };

struct Player {
    typedef std::shared_ptr<Picture> Pic;

    std::shared_ptr<Movie> movie;
    std::atomic<bool> dead{ false }, onGpu{ false }, playing{ false };
    double until = 0;               // playing stops at this time

    Player(std::shared_ptr<Movie> m, HWND w, bool mute) : movie(m), wnd(w), mute(mute) {
        videoThread = std::thread([this] { CoInitializeEx(0, COINIT_MULTITHREADED); showFrames(); CoUninitialize(); });
    }
    ~Player() {
        stop();
        { std::lock_guard<std::mutex> l(mu); quit = true; }
        wake.notify_all();
        videoThread.join();
    }

    void show(int frame) {
        { std::lock_guard<std::mutex> l(mu); target = frame; }
        wake.notify_all();
    }
    void resize(int w, int h) {
        {
            std::lock_guard<std::mutex> l(mu);
            if (w == viewW && h == viewH) return;
            viewW = w;
            viewH = h;
            cache.clear();
            spares.clear();
        }
        wake.notify_all();
    }
    Pic picture() { std::lock_guard<std::mutex> l(mu); return shown; }
    // is this frame on the screen, in the right size?
    bool isShown(int frame) { std::lock_guard<std::mutex> l(mu); return shown && shown->frame == frame && shown->w == viewW && shown->h == viewH; }

    void play(double a, double b) {
        stop();
        from = a;
        until = b;
        heard = -1;
        stopSound = false;
        started = ticks();
        playing = true;
        if (movie->sound < 0 || mute) return;
        heard = 0;
        soundThread = std::thread([this] { CoInitializeEx(0, COINIT_MULTITHREADED); playSound(); CoUninitialize(); });
    }
    void stop() {
        playing = false;
        stopSound = true;
        if (soundThread.joinable()) soundThread.join();
    }
    // The picture follows the sound that is really coming out. Without sound it follows the clock
    double now() const {
        if (heard >= 0) return from + (double)heard / soundRate;
        LARGE_INTEGER f;
        QueryPerformanceFrequency(&f);
        return from + (double)(ticks() - started) / f.QuadPart;
    }

private:
    HWND wnd;
    bool mute;
    std::thread videoThread, soundThread;

    std::mutex mu;                  // guards everything down to quit
    std::condition_variable wake;
    int target = 0, viewW = 0, viewH = 0;
    Pic shown;
    std::deque<Pic> cache;          // the latest pictures, for going back and forth
    std::vector<Pic> spares;        // thrown away pictures. Reusing their memory is a lot faster than getting new
    bool quit = false;

    double from = 0;
    std::atomic<int64_t> started{ 0 }, heard{ -1 };     // heard: samples played so far, -1 = no sound
    std::atomic<int> soundRate{ 48000 };
    std::atomic<bool> stopSound{ false };

    static int64_t ticks() { LARGE_INTEGER t; QueryPerformanceCounter(&t); return t.QuadPart; }

    // ---------------------------------------------------------------- pictures

    void recycle(Pic& p) { if (p && p.use_count() == 1 && spares.size() < 4) spares.push_back(std::move(p)); p.reset(); }

    void publish(Pic p) {
        {
            std::lock_guard<std::mutex> l(mu);
            std::swap(shown, p);
            recycle(p);
        }
        PostMessageW(wnd, WM_PICTURE, 0, 0);
    }
    void keep(const Pic& p) {
        std::lock_guard<std::mutex> l(mu);
        if (p->w != viewW || p->h != viewH) return;
        cache.push_back(p);
        size_t most = std::max<size_t>(4, 160000000 / (p->px.size() * 4 + 1));
        while (cache.size() > most) { recycle(cache.front()); cache.pop_front(); }
    }

    struct Want { int frame, w, h; };

    // waits until the window wants something it does not have. False = quit
    bool waitForWork(bool broken, Want& want, Pic& ready) {
        std::unique_lock<std::mutex> l(mu);
        wake.wait(l, [&] {
            if (quit) return true;
            return !broken && viewW > 0 && viewH > 0 && (!shown || shown->frame != target || shown->w != viewW || shown->h != viewH);
        });
        want = { target, viewW, viewH };
        ready.reset();
        for (auto& c : cache) if (c->frame == want.frame && c->w == want.w && c->h == want.h) ready = c;
        return !quit;
    }

    void showFrames() {
        VideoDecoder d(*movie);
        const int first = movie->vt().firstShown;
        bool ok = d.openAny(), worked = false;
        onGpu = d.onGpu;
        Ref<IMFSample> latest;      // what the decoder gave last, and its place
        int latestAt = -1;
        int before = -1, back = 0;  // stepping backwards: decode a few frames more, they are needed next
        ULONGLONG lastPreview = 0;

        auto convert = [&](const Want& want, int frame) {
            Pic p;
            { std::lock_guard<std::mutex> l(mu); if (!spares.empty()) { p = std::move(spares.back()); spares.pop_back(); } }
            if (!p) p = std::make_shared<Picture>();
            p->frame = frame;
            if (!d.toScreen(latest.p, want.w, want.h, *p)) p.reset();
            return p;
        };
        auto deliver = [&](const Want& want) {
            Pic p = convert(want, want.frame);
            if (!p) return false;
            keep(p);
            publish(std::move(p));
            return true;
        };

        Want want;
        Pic ready;
        while (waitForWork(!ok, want, ready)) {
            if (want.frame != before) {
                back = want.frame < before && before - want.frame <= 2 ? 16 : 0;
                before = want.frame;
            }
            if (ready) { publish(std::move(ready)); continue; }
            int at = first + want.frame, start = std::max(0, at - back);
            if (latest && latestAt == at && deliver(want)) continue;

            // go back to a key frame unless simply decoding on gets there
            int key = keyFor(movie->vt(), start);
            if (latestAt >= at || key > d.next || d.skipped >= start) { d.seek(key); latest.reset(); latestAt = -1; }
            d.from = start;

            Ref<IMFSample> s;
            int place = 0;
            switch (d.step(s, place)) {
            case VideoDecoder::Busy: break;
            case VideoDecoder::Broken: ok = false; break;
            case VideoDecoder::End: ok = latest && deliver(want); break;        // the last one there is has to do
            case VideoDecoder::Frame:
                worked = true;
                latest = std::move(s);
                latestAt = place;
                if (place >= at) ok = deliver(want);        // past it: the decoder skipped the one we want
                else if (back && place >= start) { if (Pic p = convert(want, place - first)) keep(p); }
                else if (place >= first && GetTickCount64() - lastPreview > 60 && movingOn(want.frame)) {
                    // a long way to go and the target keeps moving: show what comes by
                    if (Pic p = convert(want, place - first)) publish(std::move(p));
                    lastPreview = GetTickCount64();
                }
            }
            if (!ok && !worked && d.onGpu) {                // the graphics card can't do this one
                latest.reset();
                latestAt = -1;
                ok = d.open(false);
                onGpu = false;
            }
            if (!ok) { dead = true; PostMessageW(wnd, WM_PICTURE, 0, 0); }
        }
    }
    bool movingOn(int frame) { std::lock_guard<std::mutex> l(mu); return target != frame || playing; }

    // ---------------------------------------------------------------- sound

    void playSound() {
        AudioDecoder d(*movie);
        bool ok = d.open();
        if (ok) d.seek(from);
        WAVEFORMATEX format = { WAVE_FORMAT_PCM, 2, (DWORD)d.rate, (DWORD)d.rate * 4, 4, 16, 0 };
        HANDLE done = CreateEventW(0, 0, 0, 0);
        HWAVEOUT out = 0;
        if (!ok || waveOutOpen(&out, WAVE_MAPPER, &format, (DWORD_PTR)done, 0, CALLBACK_EVENT) != MMSYSERR_NOERROR) {
            started = ticks();      // no sound: go by the clock
            heard = -1;
            CloseHandle(done);
            return;
        }
        soundRate = d.rate;
        const int kBuffers = 5, n = d.rate / 25;        // 40 ms each
        std::vector<int16_t> pcm((size_t)n * 2 * kBuffers);
        std::vector<float> f((size_t)n * 2);
        WAVEHDR headers[kBuffers] = {};
        for (int i = 0; i < kBuffers; i++) {
            headers[i].lpData = (LPSTR)&pcm[(size_t)i * n * 2];
            headers[i].dwBufferLength = n * 4;
            waveOutPrepareHeader(out, &headers[i], sizeof(WAVEHDR));
            headers[i].dwFlags |= WHDR_DONE;
        }
        int64_t pos = llround(from * d.rate), end = llround(until * d.rate);
        while (!stopSound) {
            for (auto& h : headers) {
                if (stopSound || !(h.dwFlags & WHDR_DONE)) continue;
                d.read(pos, n, f.data());
                int16_t* o = (int16_t*)h.lpData;
                for (int i = 0; i < n * 2; i++) o[i] = pos + i / 2 < end ? (int16_t)(clamp(f[i], -1.f, 1.f) * 32767) : 0;
                pos += n;
                h.dwFlags &= ~WHDR_DONE;
                waveOutWrite(out, &h, sizeof h);
            }
            MMTIME t;
            t.wType = TIME_SAMPLES;
            if (waveOutGetPosition(out, &t, sizeof t) == MMSYSERR_NOERROR) {
                if (t.wType == TIME_SAMPLES) heard = t.u.sample;
                if (t.wType == TIME_BYTES) heard = t.u.cb / 4;
            }
            WaitForSingleObject(done, 5);
        }
        waveOutReset(out);
        for (auto& h : headers) waveOutUnprepareHeader(out, &h, sizeof h);
        waveOutClose(out);
        CloseHandle(done);
    }
};
