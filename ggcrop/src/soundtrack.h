// Reads a movie's sound from any position. Raw sound is read right here, for the rest there is a decoder on each system.
#pragma once
#include "movie.h"
#include <memory>

struct SoundTrack {
    const Movie& m;
    const Track& t;
    int rate = 0;

    SoundTrack(const Movie& m) : m(m), t(m.tracks[m.sound]) {}
    virtual ~SoundTrack() {}

    // goes there and decodes the first bit, after that rate is final
    void seek(double sec) {
        fifo.clear();
        ended = false;
        int64_t pts = llround((sec - 0.1) * t.timescale);      // a little early, so the decoder is warmed up
        next = std::partition_point(t.samples.begin(), t.samples.end(), [&](const Sample& s) { return s.pts + s.dur <= pts; }) - t.samples.begin();
        if (!raw) restart();
        float one[2];
        read(llround(sec * rate), 1, one);
    }
    // n stereo samples from position pos on, silence where there is no sound
    void read(int64_t pos, int n, float* o) {
        while (fifo.empty() || fifoAt + frames() < pos + n) {
            if (!fifo.empty() && fifoAt < pos) {
                int64_t cut = std::min(pos - fifoAt, frames());
                fifo.erase(fifo.begin(), fifo.begin() + (size_t)cut * 2);
                fifoAt += cut;
            }
            if (!(raw ? decodeRaw() : decodeMore())) break;
        }
        for (int i = 0; i < n; i++, o += 2) {
            int64_t k = pos + i - fifoAt;
            bool have = k >= 0 && k < frames();
            o[0] = have ? fifo[(size_t)k * 2] : 0;
            o[1] = have ? fifo[(size_t)k * 2 + 1] : 0;
        }
    }

protected:
    bool raw = false, ended = false;
    size_t next = 0;                    // the sample that is decoded next
    std::vector<float> work;
    Bytes bytes;

    virtual void restart() = 0;         // samples continue from another place
    virtual bool decodeMore() = 0;      // calls push() when there is something. False = that was all

    bool isRaw() const {
        switch (t.codec) {
        case fcc("sowt"): case fcc("twos"): case fcc("lpcm"): case fcc("ipcm"): case fcc("fpcm"): case fcc("in24"): case fcc("in32"): case fcc("fl32"): return true;
        }
        return false;
    }
    bool openRaw() {
        if (!t.bytesPerPacket || (t.bits != 16 && t.bits != 24 && t.bits != 32)) return false;
        rate = t.timescale;
        return raw = true;
    }
    // AAC has the real numbers in its setup
    void readAacSetup(int& rate, int& channels) const {
        static const int rates[] = { 96000, 88200, 64000, 48000, 44100, 32000, 24000, 22050, 16000, 12000, 11025, 8000, 7350 };
        if (t.extra.size() < 2) return;
        int r = (t.extra[0] & 7) << 1 | t.extra[1] >> 7, n = t.extra[1] >> 3 & 15;
        if (r < 13) rate = rates[r];
        if (n && n < 8) channels = n == 7 ? 8 : n;
    }
    bool loadNext() {
        const Sample& s = t.samples[next];
        bytes.resize(s.size);
        return m.file.read(s.off, bytes.data(), s.size);
    }
    void push(const float* f, int n, int channels, int64_t pos) {
        if (fifo.empty()) fifoAt = pos;
        int64_t gap = pos - (fifoAt + frames());
        if (gap > rate / 100) fifo.resize(fifo.size() + (size_t)std::min<int64_t>(gap, rate * 60ll) * 2);
        size_t at = fifo.size();
        fifo.resize(at + (size_t)n * 2);
        for (float* o = &fifo[0] + at; n--; f += channels, o += 2) {
            o[0] = f[0];
            o[1] = channels > 1 ? f[1] : f[0];
            if (channels < 5) continue;     // surround: center and the last two go into both sides
            o[0] = (o[0] + .7f * f[2] + .7f * f[channels - 2]) * .5f;
            o[1] = (o[1] + .7f * f[2] + .7f * f[channels - 1]) * .5f;
        }
    }

private:
    std::vector<float> fifo;            // decoded stereo sound that nobody has read yet
    int64_t fifoAt = 0;                 // position of its first sample

    int64_t frames() const { return (int64_t)fifo.size() / 2; }

    bool decodeRaw() {
        if (next >= t.samples.size() || !loadNext()) return false;
        int each = t.bits / 8, channels = std::max(1, (int)(t.bytesPerPacket / each)), n = (int)bytes.size() / (each * channels);
        work.resize((size_t)n * channels);
        const uint8_t* b = bytes.data();
        for (float& f : work) {
            uint32_t v = 0;
            for (int k = 0; k < each; k++) v = v << 8 | b[t.littleEndian ? each - 1 - k : k];
            v <<= 32 - t.bits;
            if (t.isFloat) memcpy(&f, &v, 4); else f = (int32_t)v / 2147483648.f;
            b += each;
        }
        if (n) push(work.data(), n, channels, t.samples[next].pts);
        next++;
        return true;
    }
};
