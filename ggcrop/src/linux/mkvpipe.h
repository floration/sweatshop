// Writes a Matroska stream for ffmpeg to read from a pipe. It takes every codec, any times and picture and sound at once.
#pragma once
#include "../movie.h"

struct MkvPipe {
    struct Entry {
        bool video = true;
        std::string codec;
        Bytes setup;
        int w = 0, h = 0, rate = 0, channels = 0, bits = 0;
        const char* pixels = 0;         // fourcc of uncompressed pictures
        const Color* color = 0;
        int64_t frameNs = 0;
    };
    Out o;                              // what was written and not taken away yet

    // tick: nanoseconds that one step of the times is long
    void begin(int64_t tick, const std::vector<Entry>& tracks) {
        o.b.clear();
        element(o, 0x1A45DFA3, [&](Out& d) { text(d, 0x4282, "matroska"); number(d, 0x4287, 4); number(d, 0x4285, 2); });
        id(o, 0x18538067);              // the segment, of unknown length
        o.u32(0x01ffffff);
        o.u32(0xffffffff);
        element(o, 0x1549A966, [&](Out& d) { number(d, 0x2AD7B1, tick); });
        element(o, 0x1654AE6B, [&](Out& d) { for (size_t i = 0; i < tracks.size(); i++) element(d, 0xAE, [&](Out& e) { track(e, tracks[i], (int)i + 1); }); });
    }
    // One picture or piece of sound. Returns where its n bytes go. dur 0 = not said
    uint8_t* block(int track, int64_t time, int64_t dur, size_t n, bool key) {
        const size_t head = 9, stamp = 10, body = n + 4;
        size_t group = head + body + (dur ? stamp : 0);
        id(o, 0x1F43B675);              // a cluster of its own
        size(o, stamp + (dur ? head : 0) + group);
        number(o, 0xE7, time);
        if (dur) { id(o, 0xA0); size(o, group); number(o, 0x9B, dur); }
        id(o, dur ? 0xA1 : 0xA3);
        size(o, body);
        o.u8(0x80 | track);
        o.u16(0);
        o.u8(key && !dur ? 0x80 : 0);
        return o.grow(n);
    }

private:
    static void id(Out& d, uint32_t v) { for (int shift = 24; shift >= 0; shift -= 8) if (v >> shift) d.u8(v >> shift); }
    static void size(Out& d, uint64_t n) { d.u64(n | 1ull << 56); }
    template <class F> static void element(Out& d, uint32_t type, F body) {
        Out inner;
        body(inner);
        id(d, type);
        size(d, inner.b.size());
        d.put(inner.b);
    }
    static void number(Out& d, uint32_t type, uint64_t v) { id(d, type); d.u8(0x88); d.u64(v); }
    static void real(Out& d, uint32_t type, double v) { uint64_t bits; memcpy(&bits, &v, 8); number(d, type, bits); }
    static void text(Out& d, uint32_t type, const std::string& s) { element(d, type, [&](Out& e) { e.put(s.data(), s.size()); }); }

    static void track(Out& d, const Entry& t, int index) {
        number(d, 0xD7, index);
        number(d, 0x73C5, index);
        number(d, 0x83, t.video ? 1 : 2);
        number(d, 0x9C, 0);             // no lacing
        text(d, 0x86, t.codec);
        if (!t.setup.empty()) element(d, 0x63A2, [&](Out& e) { e.put(t.setup); });
        if (t.frameNs) number(d, 0x23E383, t.frameNs);
        if (t.video) element(d, 0xE0, [&](Out& e) {
            number(e, 0xB0, t.w);
            number(e, 0xBA, t.h);
            if (t.pixels) text(e, 0x2EB524, t.pixels);
            if (t.color) element(e, 0x55B0, [&](Out& c) {
                number(c, 0x55B1, t.color->matrix);
                number(c, 0x55B9, t.color->full ? 2 : 1);
                number(c, 0x55BA, t.color->transfer);
                number(c, 0x55BB, t.color->primaries);
            });
        });
        else element(d, 0xE1, [&](Out& e) {
            real(e, 0xB5, t.rate);
            number(e, 0x9F, t.channels);
            if (t.bits) number(e, 0x6264, t.bits);
        });
    }
};
