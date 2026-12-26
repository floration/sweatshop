// What a video file is to us: tracks, and in each one a flat list of where every compressed sample sits and when it plays.
#pragma once
#include "base.h"

struct Sample {
    int64_t off, dts, pts;      // place in the file; decode and show time in track ticks, pts 0 = the first moment the player shows
    uint32_t size, dur, units;  // units: how many container samples this one stands for (raw audio is grouped)
    uint16_t desc;
    bool key;
};

struct Track {
    char type = 0;              // 'v' or 'a'
    uint32_t id = 0, timescale = 1000;
    std::vector<Sample> samples;
    int64_t endPts = INT64_MAX;
    std::vector<std::pair<int64_t, int64_t>> edits;     // files joined from several clips: the shown stretches, in order
    bool oneFormat = true;      // every sample uses the first sample entry

    // copied to the new file as they are
    Bytes stsd, hdlr;
    uint32_t flags = 3, shownW = 0, shownH = 0;         // shown size is 16.16 fixed point
    uint16_t lang = 0x55c4, altGroup = 0;
    uint8_t matrix[36] = {};

    // raw audio only
    uint32_t bytesPerPacket = 0;                        // 0 = ordinary compressed track
    uint32_t unitsPerPacket = 1, unitSize = 0;          // container samples per packet; what stsz says about their size

    // what the decoder needs
    uint32_t codec = 0;         // fourcc of the sample entry
    Bytes extra;                // avcC / hvcC / av1C body, AudioSpecificConfig, OpusHead, fLaC blocks
    int width = 0, height = 0, channels = 0, rate = 0, bits = 0, objectType = 0;
    bool littleEndian = false, isFloat = false;

    // video only: samples in the order they are shown, and the range of those a player really shows
    std::vector<uint32_t> order;
    int firstShown = 0, shown = 0;

    double sec(int64_t ticks) const { return (double)ticks / timescale; }
    bool isAvc() const { return codec == fcc("avc1") || codec == fcc("avc3"); }
    bool isHevc() const { return codec == fcc("hvc1") || codec == fcc("hev1") || codec == fcc("dvh1") || codec == fcc("dvhe"); }
    // bytes in front of every NAL unit that say how long it is, 0 = this codec has none
    int nalLength() const {
        if (isAvc() && extra.size() > 6) return (extra[4] & 3) + 1;
        if (isHevc() && extra.size() > 22) return (extra[21] & 3) + 1;
        return 0;
    }
};

struct Movie {
    std::wstring path, err;
    InFile file;
    std::vector<Track> tracks;
    int video = -1, sound = -1;         // the picture, and the sound that is heard in the preview
    Bytes ftyp;
    uint64_t created = 0;
    bool mkv = false;

    struct Part { int first, last; int64_t end; };
    std::vector<Part> parts;            // Track::edits as frames, and when the last frame ends
    std::vector<int64_t> frameStops;    // when each shown frame ends
    std::vector<int> keys;              // shown frames that are key frames

    const Track& vt() const { return tracks[video]; }
    int frames() const { return video < 0 ? 0 : vt().shown; }
    const Sample& frame(int i) const { const Track& t = vt(); return t.samples[t.order[t.firstShown + i]]; }
    int64_t frameEnd(int i) const { return frameStops[i]; }
    double endTime(int i) const { return vt().sec(frameEnd(i)); }
    double timeOf(int i) const { return i >= frames() ? endTime(frames() - 1) : vt().sec(frame(i).pts); }

    int frameAt(double sec) const {
        int64_t t = (int64_t)floor(sec * vt().timescale + 1e-3);
        int lo = 0, hi = frames() - 1;
        while (lo < hi) {
            int mid = (lo + hi + 1) / 2;
            if (frame(mid).pts <= t) lo = mid; else hi = mid - 1;
        }
        return lo;
    }
    // sound tracks that have anything in them
    std::vector<const Track*> sounds() const {
        std::vector<const Track*> r;
        for (auto& t : tracks) if (t.type == 'a' && !t.samples.empty()) r.push_back(&t);
        return r;
    }
};

// decode index of the key frame needed to show the picture at this place in Track::order
inline int keyFor(const Track& t, int place) {
    int i = (int)t.order[place];
    int64_t pts = t.samples[i].pts;
    while (i > 0 && !(t.samples[i].key && t.samples[i].pts <= pts)) i--;
    return i;
}

// SPS, PPS (and VPS) out of an avcC or hvcC: calls f(data, length) for each
template <class F> void eachParameterSet(const Track& t, F f) {
    const Bytes& e = t.extra;
    size_t p;
    auto list = [&](int count) {
        while (count-- && p + 2 <= e.size()) {
            size_t len = rd16(&e[p]);
            p += 2;
            if (p + len > e.size()) return false;
            f(&e[p], len);
            p += len;
        }
        return true;
    };
    if (t.isAvc() && e.size() > 6) {
        p = 5;
        if (p < e.size() && !list(e[p++] & 31)) return;
        if (p < e.size()) list(e[p++]);
    }
    if (t.isHevc() && e.size() > 22) {
        p = 23;
        for (int arrays = e[22]; arrays-- && p + 3 <= e.size();) {
            int count = rd16(&e[p + 1]);
            p += 3;
            if (!list(count)) return;
        }
    }
}

// rotation in quarter turns clockwise, from the track matrix
inline int turnsOf(const Track& t) {
    int a = (int)rd32(t.matrix), b = (int)rd32(t.matrix + 4);
    return b > 0x8000 ? 1 : b < -0x8000 ? 3 : a < -0x8000 ? 2 : 0;
}

// what the numbers in a picture mean, as mp4 numbers
struct Color { int primaries = 1, transfer = 1, matrix = 1; bool full = false; };

struct Size { double w, h; };

// with pixel aspect and rotation applied
inline Size shownSize(const Track& t) {
    Size s = { t.shownW / 65536.0, t.shownH / 65536.0 };
    if (s.w < 1 || s.h < 1) s = { (double)std::max(1, t.width), (double)std::max(1, t.height) };
    if (turnsOf(t) & 1) std::swap(s.w, s.h);
    return s;
}
