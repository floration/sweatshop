// The way to the speakers, through waveOut. Linux has its own in linux\soundout.h
#pragma once
#include "base.h"
#include <mmsystem.h>

struct SoundOut {
    int n = 0;                          // stereo samples in one piece, 40 ms

    bool open(int rate) {
        WAVEFORMATEX format = { WAVE_FORMAT_PCM, 2, (DWORD)rate, (DWORD)rate * 4, 4, 16, 0 };
        if (waveOutOpen(&out, WAVE_MAPPER, &format, (DWORD_PTR)done, 0, CALLBACK_EVENT) != MMSYSERR_NOERROR) { out = 0; return false; }
        n = rate / 25;
        pcm.resize((size_t)n * 2 * kBuffers);
        for (int i = 0; i < kBuffers; i++) {
            headers[i].lpData = (LPSTR)&pcm[(size_t)i * n * 2];
            headers[i].dwBufferLength = n * 4;
            waveOutPrepareHeader(out, &headers[i], sizeof(WAVEHDR));
            headers[i].dwFlags |= WHDR_DONE;
        }
        return true;
    }
    ~SoundOut() {
        if (out) {
            waveOutReset(out);
            for (auto& h : headers) waveOutUnprepareHeader(out, &h, sizeof h);
            waveOutClose(out);
        }
        CloseHandle(done);
    }
    // where the next piece goes, 0 = there is enough for now
    int16_t* room() {
        if (!(headers[next].dwFlags & WHDR_DONE)) return 0;
        return (int16_t*)headers[next].lpData;
    }
    void send() {
        WAVEHDR& h = headers[next];
        h.dwFlags &= ~WHDR_DONE;
        waveOutWrite(out, &h, sizeof h);
        next = (next + 1) % kBuffers;
    }
    // samples that came out so far, -1 = no idea
    int64_t heard() {
        MMTIME t;
        t.wType = TIME_SAMPLES;
        if (waveOutGetPosition(out, &t, sizeof t) != MMSYSERR_NOERROR) return -1;
        return t.wType == TIME_SAMPLES ? t.u.sample : t.wType == TIME_BYTES ? t.u.cb / 4 : -1;
    }
    void wait() { WaitForSingleObject(done, 5); }

private:
    enum { kBuffers = 5 };
    HWAVEOUT out = 0;
    HANDLE done = CreateEventW(0, 0, 0, 0);
    WAVEHDR headers[kBuffers] = {};
    std::vector<int16_t> pcm;
    int next = 0;
};
