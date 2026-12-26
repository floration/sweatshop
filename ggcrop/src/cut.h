// The lossless export. Compressed samples are copied byte for byte, only the index around them is new.
#pragma once
#include "open.h"

struct ClipRef {        // both frames are included
    const Movie* m;
    int first, last;
    int frames() const { return last - first + 1; }
    double sec() const { return std::max(.001, m->vt().sec(m->frameEnd(last) - m->frame(first).pts)); }
};
typedef std::vector<ClipRef> Clips;

// what an export and the window tell each other
struct Job {
    std::atomic<int> permille{ 0 }, pass{ 0 };
    std::atomic<bool> cancel{ false };
    std::wstring err;
    bool fail(const wchar_t* why) { err = why; return false; }
};

// how an export is encoded, if it is. Made in encode.h
struct Plan {
    int w = 0, h = 0;
    double fps = 30, sec = 0;
    int64_t rate = 0, cap = 0;      // bits per second of picture. More than cap gains nothing
    int soundRate = 0;
    std::vector<int> steps;         // for each clip: every how many frames one is kept
};

// ---------------------------------------------------------------- can clips be joined as they are?

// H.264 and HEVC also have key frames that do not reset the decoder. After another clip those come out in the wrong order
inline bool startsClean(const ClipRef& c) {
    const Track& t = c.m->vt();
    bool avc = t.isAvc();
    if (!avc && !t.isHevc()) return true;
    int lengthBytes = t.nalLength();
    if (!lengthBytes) return false;
    const Sample& s = t.samples[keyFor(t, t.firstShown + c.first)];
    // only the first few bytes of each NAL unit are read, not the whole picture
    for (uint32_t at = 0; at + lengthBytes < s.size;) {
        uint8_t h[5];
        if (!c.m->file.read(s.off + at, h, lengthBytes + 1)) return false;
        uint32_t len = 0;
        for (int i = 0; i < lengthBytes; i++) len = len << 8 | h[i];
        int type = avc ? h[lengthBytes] & 31 : h[lengthBytes] >> 1 & 63;
        if (avc ? type == 5 : type >= 16 && type <= 20) return true;
        at += lengthBytes;
        if (len > s.size - at) return false;
        at += len;
    }
    return false;
}

// 0 = the two can share one track, otherwise what is different
inline const wchar_t* difference(const Movie& ma, const Movie& mb) {
    const Track& a = ma.vt(), & b = mb.vt();
    if (a.width != b.width || a.height != b.height || a.shownW != b.shownW || a.shownH != b.shownH || memcmp(a.matrix, b.matrix, 36)) return L"different picture sizes";
    if (a.codec != b.codec) return L"different video codecs";
    // H.264 may differ in its headers, those can go in front of each key frame. Profile and length size have to match
    bool headersFit = a.isAvc() && a.extra.size() > 6 && b.extra.size() > 6 && a.extra[1] == b.extra[1] && a.extra[1] <= 100 && a.nalLength() == b.nalLength();
    if (a.extra != b.extra && !headersFit) return L"different video settings";
    if (a.extra.empty() && a.stsd != b.stsd) return L"different video settings";
    auto sa = ma.sounds(), sb = mb.sounds();
    if (sa.size() != sb.size()) return L"different sound tracks";
    for (size_t i = 0; i < sa.size(); i++) {
        const Track& p = *sa[i], & q = *sb[i];
        bool same = p.codec == q.codec && p.extra == q.extra && p.timescale == q.timescale && p.channels == q.channels && p.rate == q.rate && p.bits == q.bits &&
            p.bytesPerPacket == q.bytesPerPacket && p.unitsPerPacket == q.unitsPerPacket && p.unitSize == q.unitSize && p.littleEndian == q.littleEndian && p.isFloat == q.isFloat;
        if (!same) return L"different sound formats";
    }
    return 0;
}

inline bool canJoin(const Clips& clips, std::wstring& why) {
    for (auto& c : clips) if (c.m != clips[0].m) if (const wchar_t* d = difference(*clips[0].m, *c.m)) { why = d; return false; }
    if (clips.size() < 2) return true;
    for (auto& c : clips) for (auto& t : c.m->tracks) if (!t.oneFormat) { why = L"a format change inside a clip"; return false; }
    for (size_t i = 1; i < clips.size(); i++) if (!startsClean(clips[i])) { why = L"no clean key frame to join at"; return false; }
    return true;
}

// ---------------------------------------------------------------- what goes into the new file

struct CutSample : Sample {
    int clip = 0;
    bool headers = false;       // that clip's decoder headers go in front
};

struct CutTrack {
    const Track* t = 0;                                 // of the first clip
    uint32_t timescale = 1;
    std::vector<CutSample> samples;
    struct Edit { int64_t len, at; };                   // len in movie ticks, at in track ticks, -1 = nothing
    std::vector<Edit> edits;
    struct Chunk { size_t first, n; int64_t off; };
    std::vector<Chunk> chunks;
    int64_t shift = 0;                                  // added to every show time so that none is before its decode time
    int64_t soundEnd = -1;                              // where the last clip's sound stops, -1 = it had none
    size_t offsetsAt = 0;                               // where writeMoov put the chunk offsets

    int64_t length() const { int64_t n = 0; for (auto& e : edits) n += e.len; return n; }
};

struct Cut {
    const Clips& clips;
    std::vector<CutTrack> tracks;                       // the picture first
    uint32_t videoScale = 1, movieScale = 1;
    std::vector<Bytes> headers;                         // for each clip, only if they differ

    Cut(const Clips& c) : clips(c) {}
    // a time of this clip's picture, in ticks of the new file
    int64_t scaled(const Track& v, int64_t t) const {
        if (v.timescale == videoScale) return t;
        if (videoScale % v.timescale == 0) return t * (int64_t)(videoScale / v.timescale);
        return llround((double)t * videoScale / v.timescale);
    }
};

inline void pickTimescales(Cut& c) {
    uint64_t common = 1;        // one that all clips' times fit into exactly
    for (auto& r : c.clips) {
        uint64_t ts = r.m->vt().timescale, a = common, b = ts;
        while (b) { uint64_t rest = a % b; a = b; b = rest; }
        common = std::min<uint64_t>(common / a * ts, 1ull << 40);
    }
    c.videoScale = common <= 60000000 ? (uint32_t)common : 1000000;
    c.movieScale = c.videoScale;
    while (c.movieScale < 10000) c.movieScale *= 2;
}

// SPS and PPS, each with its length in front, as they appear inside samples
inline Bytes avcHeaders(const Track& t) {
    Bytes o;
    int lengthBytes = t.nalLength();
    eachParameterSet(t, [&](const uint8_t* p, size_t n) {
        for (int i = lengthBytes - 1; i >= 0; i--) o.push_back((uint8_t)(n >> (8 * i)));
        o.insert(o.end(), p, p + n);
    });
    return o;
}

// ffmpeg and Chromium start each clip at the decode time of its first shown picture in file order, not at its show time.
// This is the distance between the two. Decode times are free to move, so every clip gets the same one
inline int64_t decodeLead(const Cut& c, const ClipRef& r) {
    const Track& v = r.m->vt();
    int64_t pts = r.m->frame(r.first).pts;
    int i = keyFor(v, v.firstShown + r.first);
    while (v.samples[i].pts < pts) i++;
    return c.scaled(v, pts) - c.scaled(v, v.samples[i].dts);
}

// the part of a raw audio sample between two times, in whole packets. False = nothing is left
inline bool trimRaw(CutSample& s, const Track& t, int64_t from, int64_t to) {
    uint32_t packet = t.unitsPerPacket, skip = s.pts < from ? (uint32_t)(from - s.pts) / packet * packet : 0;
    s.off += (int64_t)(skip / packet) * t.bytesPerPacket;
    s.pts += skip;
    s.dts += skip;
    s.units -= skip;
    if (s.pts + s.units > to) s.units = std::min(s.units, (uint32_t)(to - s.pts + packet - 1) / packet * packet);
    s.dur = s.units;
    s.size = (s.units + packet - 1) / packet * t.bytesPerPacket;
    return s.units != 0;
}

// Adds one clip behind the ones before it. Everything of it moves by the same time, so even a player that ignores the
// edit list keeps picture and sound together. place: where it goes, in videoScale ticks
inline void addClip(Cut& c, int clip, int64_t extraLead, int64_t& place) {
    const ClipRef& r = c.clips[clip];
    const Movie& m = *r.m;
    const Track& v = m.vt();
    CutTrack& pic = c.tracks[0];
    int64_t start = c.scaled(v, m.frame(r.first).pts), stop = c.scaled(v, m.frameEnd(r.last));
    int64_t lowest = INT64_MAX, highest = stop;

    // from the key frame the first one depends on to the last sample that is needed
    int key = keyFor(v, v.firstShown + r.first), lastSample = key;
    for (int i = r.first; i <= r.last; i++) lastSample = std::max(lastSample, (int)v.order[v.firstShown + i]);
    size_t firstNew = pic.samples.size();
    for (int i = key; i <= lastSample; i++) {
        CutSample s;
        (Sample&)s = v.samples[i];
        s.clip = clip;
        int64_t shownUntil = c.scaled(v, s.pts + s.dur), decodedUntil = c.scaled(v, s.dts + s.dur);
        s.pts = c.scaled(v, s.pts);
        s.dts = c.scaled(v, s.dts);
        s.dur = (uint32_t)(decodedUntil - s.dts);
        s.dts -= extraLead;
        if (!c.headers.empty() && s.key) { s.headers = true; s.size += (uint32_t)c.headers[clip].size(); }
        pic.shift = std::max(pic.shift, s.dts - s.pts);
        lowest = std::min({ lowest, s.dts, s.pts });
        highest = std::max({ highest, shownUntil, decodedUntil - extraLead });
        pic.samples.push_back(s);
    }

    int64_t copiedFrom = std::min(start, c.scaled(v, v.samples[key].pts));
    auto sounds = m.sounds();
    std::vector<size_t> firstSound(c.tracks.size());
    std::vector<int64_t> soundStart(c.tracks.size());
    for (size_t i = 1; i < c.tracks.size(); i++) {
        const Track& t = *sounds[i - 1];
        CutTrack& o = c.tracks[i];
        auto ticks = [&](int64_t x) { return llround((double)x * t.timescale / c.videoScale); };
        int64_t from = ticks(start), to = std::min<int64_t>(ticks(stop), t.endPts);
        firstSound[i] = o.samples.size();
        soundStart[i] = from;
        // sound begins with the copied picture, and at least 80 ms early so the decoder is warmed up
        int64_t early = std::min<int64_t>(ticks(copiedFrom), from - t.timescale * 2 / 25);
        for (auto& in : t.samples) {
            if (in.pts + in.dur <= early || in.pts >= to) continue;
            CutSample s;
            (Sample&)s = in;
            s.clip = clip;
            if (t.bytesPerPacket && s.units == s.dur && !trimRaw(s, t, early, to)) continue;
            o.samples.push_back(s);
        }
        o.soundEnd = -1;
        if (o.samples.size() == firstSound[i]) continue;
        const Sample& a = o.samples[firstSound[i]], & z = o.samples.back();
        lowest = std::min(lowest, (int64_t)floor((double)a.pts * c.videoScale / t.timescale));
        highest = std::max(highest, (int64_t)ceil((double)(z.pts + z.dur) * c.videoScale / t.timescale));
        o.soundEnd = std::min<int64_t>(to, z.pts + z.dur);
    }

    int64_t by = place - lowest, len = (stop - start) * (c.movieScale / c.videoScale);
    place = highest + by + 1;
    auto move = [](CutTrack& t, size_t from, int64_t by) { for (size_t i = from; i < t.samples.size(); i++) { t.samples[i].pts += by; t.samples[i].dts += by; } };
    move(pic, firstNew, by);
    pic.edits.push_back({ len, start + by });
    for (size_t i = 1; i < c.tracks.size(); i++) {
        CutTrack& o = c.tracks[i];
        int64_t soundBy = llround((double)by * o.timescale / c.videoScale);
        move(o, firstSound[i], soundBy);
        o.edits.push_back({ len, soundStart[i] + soundBy });
        if (o.soundEnd >= 0) o.soundEnd += soundBy;
    }
}

// Lets every track's time start with its first sample, and shortens the edits of sound that ends before the picture or
// begins after it. False = nothing of this track is heard
inline bool settleEdits(CutTrack& t, bool sound, uint32_t movieScale) {
    if (t.samples.empty()) return false;
    int64_t zero = t.samples[0].dts;
    for (auto& s : t.samples) { s.pts -= zero; s.dts -= zero; }
    for (auto& e : t.edits) e.at += t.shift - zero;
    if (!sound) return true;

    auto movieTicks = [&](int64_t x) { return (int64_t)llround((double)x * movieScale / t.timescale); };
    auto& last = t.edits.back();
    if (t.soundEnd >= 0) last.len = std::min(last.len, movieTicks(t.soundEnd - zero - last.at));
    if (last.len <= 0 || t.soundEnd < 0) t.edits.pop_back();
    if (!t.edits.empty() && t.edits[0].at < 0) {
        int64_t gap = std::min(t.edits[0].len, movieTicks(-t.edits[0].at)), rest = t.edits[0].len - gap;
        t.edits[0] = { gap, -1 };
        if (rest > 0) t.edits.insert(t.edits.begin() + 1, { rest, 0 });
    }
    for (auto& e : t.edits) if (e.at >= 0) return true;
    return false;
}

// ---------------------------------------------------------------- the data

struct Range { int clip; bool headers; int64_t off, n; };

// Tracks interleaved by time, half a second of each at once. Returns how many bytes it all is
inline int64_t layOut(Cut& c, std::vector<Range>& copy) {
    std::vector<size_t> pos(c.tracks.size());
    int64_t at = 0;
    for (;;) {
        CutTrack* t = 0;        // the one that is furthest behind
        size_t* next = 0;
        double time = 0;
        for (size_t i = 0; i < c.tracks.size(); i++) {
            CutTrack& x = c.tracks[i];
            if (pos[i] == x.samples.size()) continue;
            double sec = (double)x.samples[pos[i]].dts / x.timescale;
            if (!t || sec < time) { t = &x; next = &pos[i]; time = sec; }
        }
        if (!t) return at;
        size_t first = *next, i = first;
        CutTrack::Chunk chunk = { first, 0, at };
        for (; i < t->samples.size(); i++) {
            const CutSample& s = t->samples[i];
            if (s.desc != t->samples[first].desc || (i > first && (double)s.dts / t->timescale >= time + 0.5)) break;
            int64_t own = s.size;
            if (s.headers) {
                int64_t n = (int64_t)c.headers[s.clip].size();
                copy.push_back({ s.clip, true, 0, n });
                own -= n;
            }
            bool follows = !copy.empty() && !copy.back().headers && copy.back().clip == s.clip && copy.back().off + copy.back().n == s.off;
            if (follows) copy.back().n += own; else copy.push_back({ s.clip, false, s.off, own });
            at += s.size;
        }
        chunk.n = i - first;
        t->chunks.push_back(chunk);
        *next = i;
    }
}

// Reads many small pieces that lie close together with few reads. Samples in an mkv all have a header between them
struct ReadAhead {
    const InFile* file = 0;
    int64_t at = 0;
    size_t have = 0;
    Bytes buf = Bytes(256 << 10);

    bool read(const InFile& f, int64_t off, uint8_t* d, size_t n) {
        if (n > buf.size() / 4) return f.read(off, d, n);
        if (&f != file || off < at || off + (int64_t)n > at + (int64_t)have) {
            file = &f;
            at = off;
            have = (size_t)std::min<int64_t>(buf.size(), f.size - off);
            if (have < n || !f.read(at, buf.data(), have)) { file = 0; return false; }
        }
        memcpy(d, buf.data() + (off - at), n);
        return true;
    }
};

inline bool writeAll(HANDLE h, const uint8_t* p, size_t n, Job& job) {
    DWORD wrote = 0;
    if (n && (!WriteFile(h, p, (DWORD)n, &wrote, 0) || wrote != n)) return job.fail(L"Writing failed. Is the disk full?");
    return true;
}

inline bool copyRanges(HANDLE h, const Cut& c, const std::vector<Range>& copy, int64_t total, Job& job) {
    Bytes buf(4 << 20);
    size_t fill = 0;
    int64_t done = 0;
    ReadAhead ahead;
    for (auto& r : copy) {
        for (int64_t off = r.off, left = r.n; left;) {
            size_t n = (size_t)std::min<int64_t>(left, buf.size() - fill);
            if (r.headers) memcpy(&buf[fill], &c.headers[r.clip][(size_t)off], n);
            else if (!ahead.read(c.clips[r.clip].m->file, off, &buf[fill], n)) return job.fail(L"Reading the source failed.");
            fill += n; off += n; left -= n; done += n;
            if (fill < buf.size()) continue;
            if (job.cancel) return job.fail(L"Canceled.");
            if (!writeAll(h, buf.data(), fill, job)) return false;
            fill = 0;
            job.permille = std::max<int>(job.permille, (int)(done * 1000 / total));
        }
    }
    return job.cancel ? job.fail(L"Canceled.") : writeAll(h, buf.data(), fill, job);
}

// ---------------------------------------------------------------- the index

inline void writeStbl(Out& o, CutTrack& c, const std::vector<uint32_t>& ticks, bool wideOffsets) {
    const Track& t = *c.t;
    size_t n = c.samples.size();
    bool raw = t.bytesPerPacket != 0;
    // runs of equal values, the way stts and ctts want them
    auto runs = [&](auto value) {
        o.counted([&] {
            uint32_t entries = 0;
            for (size_t i = 0; i < n; entries++) {
                uint32_t v = value(i), count = 0;
                while (i < n && value(i) == v) { count++; i++; }
                o.u32(count);
                o.u32(v);
            }
            return entries;
        });
    };
    auto late = [&](size_t i) { return (uint32_t)(c.samples[i].pts - c.samples[i].dts + c.shift); };
    bool anyLate = false, allKey = true;
    for (size_t i = 0; i < n; i++) { anyLate |= late(i) != 0; allKey &= c.samples[i].key; }

    o.put(t.stsd);
    o.fullBox("stts", 0, [&] {
        if (!raw) { runs([&](size_t i) { return ticks[i]; }); return; }
        // every unit lasts one tick, the last one before a gap also covers the gap
        o.counted([&] {
            uint32_t entries = 0, units = 0;
            auto entry = [&](uint32_t count, uint32_t each) { if (count) { o.u32(count); o.u32(each); entries++; } };
            for (size_t i = 0; i < n; i++) {
                uint32_t own = c.samples[i].units;
                units += own;
                if (i + 1 == n || ticks[i] <= own) continue;
                entry(units - 1, 1);
                entry(1, 1 + ticks[i] - own);
                units = 0;
            }
            entry(units, 1);
            return entries;
        });
    });
    if (anyLate && !raw) o.fullBox("ctts", 0, [&] { runs(late); });
    if (!allKey) o.fullBox("stss", 0, [&] {
        o.counted([&] {
            uint32_t entries = 0;
            for (size_t i = 0; i < n; i++) if (c.samples[i].key) { o.u32((uint32_t)i + 1); entries++; }
            return entries;
        });
    });
    o.fullBox("stsc", 0, [&] {
        o.counted([&] {
            uint32_t entries = 0, lastUnits = 0, lastDesc = 0;
            for (size_t i = 0; i < c.chunks.size(); i++) {
                auto& h = c.chunks[i];
                uint32_t units = raw ? 0 : (uint32_t)h.n, desc = c.samples[h.first].desc;
                if (raw) for (size_t k = 0; k < h.n; k++) units += c.samples[h.first + k].units;
                if (units == lastUnits && desc == lastDesc) continue;
                o.u32((uint32_t)i + 1); o.u32(units); o.u32(desc);
                lastUnits = units;
                lastDesc = desc;
                entries++;
            }
            return entries;
        });
    });
    o.fullBox("stsz", 0, [&] {
        if (raw) {
            uint32_t units = 0;
            for (auto& s : c.samples) units += s.units;
            o.u32(t.unitSize);
            o.u32(units);
            return;
        }
        o.u32(0);
        o.u32((uint32_t)n);
        uint8_t* p = o.grow(n * 4);
        for (auto& s : c.samples) { wr32(p, s.size); p += 4; }
    });
    auto offsets = [&] {
        o.u32((uint32_t)c.chunks.size());
        c.offsetsAt = o.b.size();       // filled in once it is known where the data begins
        o.zero(c.chunks.size() * (wideOffsets ? 8 : 4));
    };
    if (wideOffsets) o.fullBox("co64", 0, offsets); else o.fullBox("stco", 0, offsets);
}

inline void writeMoov(Out& o, Cut& c, bool wideOffsets) {
    const uint64_t created = c.clips[0].m->created;
    int64_t total = 0;
    for (auto& t : c.tracks) total = std::max(total, t.length());
    bool wide = total > 0xffffffffll || created > 0xffffffffull;
    auto num = [&](bool wide, int64_t v) { if (wide) o.u64(v); else o.u32((uint32_t)v); };
    auto version = [](bool wide) { return wide ? 0x01000000u : 0u; };

    o.box("moov", [&] {
        o.fullBox("mvhd", version(wide), [&] {
            num(wide, created); num(wide, created); o.u32(c.movieScale); num(wide, total);
            o.u32(0x10000); o.u16(0x100); o.zero(10);
            o.u32(0x10000); o.zero(12); o.u32(0x10000); o.zero(12); o.u32(0x40000000);
            o.zero(24); o.u32((uint32_t)c.tracks.size() + 1);
        });
        uint32_t id = 0;
        for (auto& ct : c.tracks) {
            const Track& t = *ct.t;
            size_t n = ct.samples.size();
            std::vector<uint32_t> ticks(n);     // how long each sample lasts
            int64_t media = 0;
            for (size_t i = 0; i < n; i++) {
                ticks[i] = i + 1 < n ? (uint32_t)std::max<int64_t>(0, ct.samples[i + 1].dts - ct.samples[i].dts) : ct.samples[i].dur;
                media += ticks[i];
            }
            o.box("trak", [&] {
                o.fullBox("tkhd", version(wide) | t.flags, [&] {
                    num(wide, created); num(wide, created); o.u32(++id); o.u32(0); num(wide, ct.length());
                    o.zero(8); o.u16(0); o.u16(t.altGroup); o.u16(t.type == 'a' ? 0x100 : 0); o.u16(0);
                    o.put(t.matrix, 36); o.u32(t.shownW); o.u32(t.shownH);
                });
                o.box("edts", [&] {
                    bool wideEdits = total > 0xffffffffll;
                    for (auto& e : ct.edits) wideEdits |= e.at > 0x7fffffffll;
                    o.fullBox("elst", version(wideEdits), [&] {
                        o.u32((uint32_t)ct.edits.size());
                        for (auto& e : ct.edits) { num(wideEdits, e.len); num(wideEdits, e.at); o.u32(0x10000); }
                    });
                });
                o.box("mdia", [&] {
                    bool wideMedia = media > 0xffffffffll || wide;
                    o.fullBox("mdhd", version(wideMedia), [&] {
                        num(wideMedia, created); num(wideMedia, created); o.u32(ct.timescale); num(wideMedia, media);
                        o.u16(t.lang); o.u16(0);
                    });
                    o.put(t.hdlr);
                    o.box("minf", [&] {
                        if (t.type == 'v') o.fullBox("vmhd", 1, [&] { o.zero(8); });
                        else o.fullBox("smhd", 0, [&] { o.zero(4); });
                        o.box("dinf", [&] { o.fullBox("dref", 0, [&] { o.u32(1); o.fullBox("url ", 1, [] {}); }); });
                        o.box("stbl", [&] { writeStbl(o, ct, ticks, wideOffsets); });
                    });
                });
            });
        }
    });
}

// ---------------------------------------------------------------- export

// The clips one after the other. Copying starts at the key frame a clip's first frame depends on, an edit list makes
// players show exactly the marked frames
inline bool exportCut(const Clips& clips, const std::wstring& path, Job& job) {
    const Movie& m = *clips[0].m;
    Cut c(clips);
    pickTimescales(c);
    c.tracks.resize(1);
    c.tracks[0].t = &m.vt();
    c.tracks[0].timescale = c.videoScale;
    for (const Track* t : m.sounds()) {
        c.tracks.emplace_back();
        c.tracks.back().t = t;
        c.tracks.back().timescale = t->timescale;
    }
    bool mixed = false;
    for (auto& r : clips) mixed |= r.m->vt().extra != m.vt().extra;
    if (mixed) for (auto& r : clips) c.headers.push_back(avcHeaders(r.m->vt()));

    std::vector<int64_t> lead;
    for (auto& r : clips) lead.push_back(decodeLead(c, r));
    int64_t most = *std::max_element(lead.begin(), lead.end()), place = 0;
    for (size_t i = 0; i < clips.size(); i++) addClip(c, (int)i, most - lead[i], place);
    for (size_t i = c.tracks.size(); i-- > 0;) if (!settleEdits(c.tracks[i], i > 0, c.movieScale)) c.tracks.erase(c.tracks.begin() + i);

    std::vector<Range> copy;
    int64_t total = layOut(c, copy);
    bool wideOffsets = total > 0xf0000000ll;
    Out o;
    o.put(m.ftyp);
    writeMoov(o, c, wideOffsets);
    int64_t base = o.b.size() + 16;
    for (auto& t : c.tracks) {
        uint8_t* p = &o.b[t.offsetsAt];
        for (auto& h : t.chunks) if (wideOffsets) { wr64(p, base + h.off); p += 8; } else { wr32(p, (uint32_t)(base + h.off)); p += 4; }
    }
    o.u32(1); o.type("mdat"); o.u64(total + 16);

    std::wstring part = path + L".part";
    HANDLE h = CreateFileW(part.c_str(), GENERIC_WRITE, 0, 0, CREATE_ALWAYS, FILE_ATTRIBUTE_NORMAL, 0);
    if (h == INVALID_HANDLE_VALUE) return job.fail(L"Can't write to this folder.");
    bool ok = writeAll(h, o.b.data(), o.b.size(), job) && copyRanges(h, c, copy, total, job);
    CloseHandle(h);
    if (ok && !MoveFileExW(part.c_str(), path.c_str(), 0)) ok = job.fail(L"Can't create the output file.");
    if (!ok) DeleteFileW(part.c_str());
    return ok;
}
