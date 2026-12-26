// Reads mp4, mov and m4v, also fragmented ones.
#pragma once
#include "movie.h"

struct Box {
    uint32_t type = 0;
    const uint8_t* p = 0;       // the body
    size_t n = 0;
    const uint8_t* start = 0;   // with its header
    size_t full = 0;
    const uint8_t* end() const { return p + n; }
};

inline bool nextBox(const uint8_t*& p, const uint8_t* end, Box& b) {
    if (end - p < 8) return false;
    uint64_t size = rd32(p);
    size_t header = 8;
    b.type = rd32(p + 4);
    if (size == 1) {
        if (end - p < 16) return false;
        size = rd64(p + 8);
        header = 16;
    }
    if (size == 0) size = end - p;
    if (size < header || size > (uint64_t)(end - p)) return false;
    b.start = p;
    b.full = (size_t)size;
    b.p = p + header;
    b.n = (size_t)size - header;
    p += size;
    return true;
}

template <class F> void eachBox(const uint8_t* p, const uint8_t* end, F f) {
    Box b;
    while (nextBox(p, end, b)) f(b);
}

inline bool findBox(const uint8_t* p, const uint8_t* end, uint32_t type, Box& b) {
    while (nextBox(p, end, b)) if (b.type == type) return true;
    return false;
}
inline bool findBox(const Box& in, const char (&type)[5], Box& b) { return findBox(in.p, in.end(), fcc(type), b); }

// ---------------------------------------------------------------- stsd: which codec, and its settings

inline void parseEsds(Track& t, const Box& b) {
    const uint8_t* p = b.p + 4, * e = b.end();
    while (p < e) {
        int tag = *p++;
        uint32_t len = 0;
        for (int i = 0; i < 4 && p < e; i++) {
            uint8_t c = *p++;
            len = len << 7 | (c & 127);
            if (!(c & 128)) break;
        }
        if (tag == 3) {             // ES descriptor: step inside
            if (e - p < 3) return;
            int flags = p[2];
            p += 3;
            if (flags & 0x80) p += 2;
            if (flags & 0x40) { if (p >= e) return; p += 1 + *p; }
            if (flags & 0x20) p += 2;
        } else if (tag == 4) {      // decoder config: step inside
            if (e - p < 13) return;
            t.objectType = p[0];
            p += 13;
        } else {
            if (tag == 5 && len <= (uint32_t)(e - p)) t.extra.assign(p, p + len);
            return;
        }
    }
}

inline void parseAudioBoxes(Track& t, const uint8_t* p, const uint8_t* end) {
    eachBox(p, end, [&](const Box& b) {
        const uint8_t* q = b.p;
        switch (b.type) {
        case fcc("esds"): parseEsds(t, b); break;
        case fcc("wave"): parseAudioBoxes(t, b.p, b.end()); break;
        case fcc("enda"): if (b.n >= 2 && q[1]) t.littleEndian = true; break;
        case fcc("pcmC"): if (b.n >= 6) { t.bits = q[5]; if (q[4] & 1) t.littleEndian = true; } break;
        case fcc("dfLa"):
            if (b.n <= 4) break;
            t.extra = { 'f', 'L', 'a', 'C' };
            t.extra.insert(t.extra.end(), q + 4, b.end());
            break;
        case fcc("dOps"):           // the same as OpusHead, but big-endian
            if (b.n < 11) break;
            t.extra = { 'O','p','u','s','H','e','a','d', 1, q[1], q[3], q[2], q[7], q[6], q[5], q[4], q[9], q[8] };
            t.extra.insert(t.extra.end(), q + 10, b.end());
            break;
        }
    });
}

inline void parseStsd(Track& t) {
    if (t.stsd.size() < 24) return;
    const uint8_t* p = t.stsd.data() + 16;
    Box b;
    if (!nextBox(p, t.stsd.data() + t.stsd.size(), b)) return;
    t.codec = b.type;

    if (t.type == 'v') {
        if (b.n < 78) return;
        t.width = rd16(b.p + 24);
        t.height = rd16(b.p + 26);
        eachBox(b.p + 78, b.end(), [&](const Box& c) {
            if (c.type == fcc("avcC") || c.type == fcc("hvcC") || c.type == fcc("av1C") || c.type == fcc("vpcC")) t.extra.assign(c.p, c.end());
        });
        return;
    }

    if (b.n < 28) return;
    int version = rd16(b.p + 8);
    t.channels = rd16(b.p + 16);
    t.bits = rd16(b.p + 18);
    t.rate = rd16(b.p + 24);
    size_t boxes = 28;
    if (version == 1 && b.n >= 44) {
        t.unitsPerPacket = std::max(1u, rd32(b.p + 28));
        t.bytesPerPacket = rd32(b.p + 36);
        boxes = 44;
    }
    if (version == 2 && b.n >= 64) {
        uint64_t bits = rd64(b.p + 32);
        double rate;
        memcpy(&rate, &bits, 8);
        t.rate = (int)rate;
        t.channels = rd32(b.p + 40);
        t.bits = rd32(b.p + 48);
        int flags = rd32(b.p + 52);
        if (flags & 1) t.isFloat = true;
        if (!(flags & 2)) t.littleEndian = true;
        boxes = 64;
    }
    switch (t.codec) {
    case fcc("sowt"): t.littleEndian = true; break;
    case fcc("in24"): t.bits = 24; break;
    case fcc("in32"): t.bits = 32; break;
    case fcc("fl32"): t.bits = 32; t.isFloat = true; break;
    case fcc("fpcm"): t.isFloat = true; break;
    }
    if (boxes < b.n) parseAudioBoxes(t, b.p + boxes, b.end());
}

// ---------------------------------------------------------------- trak

// Edit list: a leading gap, then where in the media the first shown moment is. Returns the media time that becomes 0.
inline int64_t parseEdits(Track& t, const Box& trak, uint32_t movieScale) {
    Box edts, b;
    if (!findBox(trak, "edts", edts) || !findBox(edts, "elst", b) || b.n < 8) return 0;
    bool wide = b.p[0] == 1, have = false;
    size_t entry = wide ? 20 : 12;
    int64_t gap = 0, start = 0, stop = INT64_MAX;
    std::vector<std::pair<int64_t, int64_t>> edits;
    const uint8_t* q = b.p + 8;
    for (uint32_t i = 0, n = rd32(b.p + 4); i < n && (size_t)(q - b.p) + entry <= b.n; i++, q += entry) {
        int64_t length = wide ? (int64_t)rd64(q) : rd32(q);
        int64_t from = wide ? (int64_t)rd64(q + 8) : (int32_t)rd32(q + 4);
        int64_t ticks = llround((double)length * t.timescale / movieScale);
        if (from < 0) {
            if (!have) gap += ticks;
            continue;
        }
        int64_t to = length ? from + ticks : INT64_MAX;
        start = have ? std::min(start, from) : from;
        stop = have ? std::max(stop, to) : to;
        have = true;
        // pieces that simply follow each other are one piece
        if (!edits.empty() && llabs(edits.back().second - from) <= t.timescale / 500) edits.back().second = to;
        else edits.push_back({ from, to });
    }
    int64_t zero = start - gap;
    if (stop != INT64_MAX) t.endPts = stop - zero;
    if (edits.size() > 1) for (auto& e : edits) t.edits.push_back({ e.first - zero, e.second == INT64_MAX ? e.second : e.second - zero });
    return zero;
}

// a box that is a count and then entries of one size
struct Table {
    const uint8_t* p = 0;
    uint32_t n = 0;
    Table(const Box& stbl, const char (&type)[5], size_t entry) {
        Box b;
        if (!findBox(stbl, type, b) || b.n < 8) return;
        p = b.p + 8;
        n = std::min<uint32_t>(rd32(b.p + 4), (uint32_t)((b.n - 8) / entry));
    }
};

// stts and ctts: "the next count samples have this value"
struct Runs {
    Table t;
    uint32_t at = 0, left = 0;
    Runs(const Table& t) : t(t), left(t.n ? rd32(t.p) : 0) {}
    void settle() { while (!left && at + 1 < t.n) left = rd32(t.p + ++at * 8); }
    uint32_t value() const { return rd32(t.p + at * 8 + 4); }
};

inline void parseSampleTables(Track& t, const Box& stbl) {
    Table chunks(stbl, "stco", 4);
    bool wide = !chunks.p;
    if (wide) chunks = Table(stbl, "co64", 8);
    Table times(stbl, "stts", 8), shifts(stbl, "ctts", 8), layout(stbl, "stsc", 12), keys(stbl, "stss", 4);
    Box sizes;
    if (!chunks.p || !times.p || !layout.p || !layout.n || !findBox(stbl, "stsz", sizes) || sizes.n < 12) return;

    uint32_t oneSize = rd32(sizes.p + 4), total = rd32(sizes.p + 8);
    if (!oneSize) total = std::min<uint32_t>(total, (uint32_t)((sizes.n - 12) / 4));

    // raw audio has one entry per tick. Those are kept in groups of up to 1024
    bool raw = t.type == 'a' && oneSize && times.n && rd32(times.p + 4) == 1 && t.unitsPerPacket <= 1024;
    if (raw) {
        t.unitSize = oneSize;
        if (!t.bytesPerPacket || oneSize != 1) { t.bytesPerPacket = oneSize; t.unitsPerPacket = 1; }
    } else { t.bytesPerPacket = 0; t.unitsPerPacket = 1; }
    t.samples.reserve(raw ? total / 1024 + chunks.n : total);

    Runs dur(times), shift(shifts);
    uint32_t run = 0, key = 0, done = 0;
    int64_t dts = 0;
    for (uint32_t c = 0; c < chunks.n && done < total; c++) {
        while (run + 1 < layout.n && rd32(layout.p + (run + 1) * 12) <= c + 1) run++;
        uint32_t inChunk = std::min(rd32(layout.p + run * 12 + 4), total - done);
        uint16_t desc = (uint16_t)rd32(layout.p + run * 12 + 8);
        int64_t off = wide ? (int64_t)rd64(chunks.p + (size_t)c * 8) : rd32(chunks.p + (size_t)c * 4);

        while (raw && inChunk) {
            uint32_t most = std::min(inChunk, 1024 / t.unitsPerPacket * t.unitsPerPacket), units = 0, ticks = 0;
            while (units < most) {      // a unit longer than one tick is followed by a gap: end the group there
                dur.settle();
                uint32_t each = dur.value(), take = most - units;
                if (dur.left) take = std::min(take, dur.left);
                if (each > 1) take = 1;
                units += take;
                ticks += take * std::max(1u, each);
                if (dur.left) dur.left -= take;
                if (each > 1 && units % t.unitsPerPacket == 0) break;
            }
            uint32_t bytes = (units + t.unitsPerPacket - 1) / t.unitsPerPacket * t.bytesPerPacket;
            t.samples.push_back({ off, dts, dts, bytes, ticks, units, desc, true });
            off += bytes;
            dts += ticks;
            inChunk -= units;
            done += units;
        }
        if (raw) continue;

        for (uint32_t i = 0; i < inChunk; i++, done++) {
            uint32_t ticks = 1;
            if (times.n) {
                dur.settle();
                ticks = dur.value();
                if (dur.left) dur.left--;
            }
            int32_t late = 0;
            if (shifts.n) {
                shift.settle();
                if (shift.left) { late = (int32_t)shift.value(); shift.left--; }
            }
            bool isKey = !keys.p;       // no list: every sample is one
            if (keys.p) {
                while (key < keys.n && rd32(keys.p + key * 4) < done + 1) key++;
                isKey = key < keys.n && rd32(keys.p + key * 4) == done + 1;
            }
            uint32_t size = oneSize ? oneSize : rd32(sizes.p + 12 + (size_t)done * 4);
            t.samples.push_back({ off, dts, dts + late, size, ticks, 1, desc, isKey });
            off += size;
            dts += ticks;
        }
    }
}

// zeros: for each track the media time that became 0. Fragments need it, their times start from the media's own zero
inline void parseTrak(Movie& m, const Box& trak, uint32_t movieScale, std::vector<int64_t>& zeros) {
    Track t;
    Box mdia, minf, stbl, hdlr, tkhd, mdhd, stsd;
    if (!findBox(trak, "mdia", mdia) || !findBox(mdia, "minf", minf) || !findBox(minf, "stbl", stbl)) return;
    if (!findBox(mdia, "hdlr", hdlr) || hdlr.n < 12) return;
    uint32_t kind = rd32(hdlr.p + 8);
    t.type = kind == fcc("vide") ? 'v' : kind == fcc("soun") ? 'a' : 0;
    if (!t.type) return;
    t.hdlr.assign(hdlr.start, hdlr.end());

    if (!findBox(trak, "tkhd", tkhd) || tkhd.n < 84) return;
    bool wide = tkhd.p[0] == 1;
    if (wide && tkhd.n < 96) return;
    const uint8_t* q = tkhd.p + (wide ? 12 : 0);
    t.flags = rd32(tkhd.p) & 0xffffff;
    t.id = rd32(tkhd.p + (wide ? 20 : 12));
    t.altGroup = (uint16_t)rd16(q + 34);
    memcpy(t.matrix, q + 40, 36);
    t.shownW = rd32(q + 76);
    t.shownH = rd32(q + 80);

    if (!findBox(mdia, "mdhd", mdhd) || mdhd.n < 24) return;
    wide = mdhd.p[0] == 1;
    if (wide && mdhd.n < 34) return;
    t.timescale = rd32(mdhd.p + (wide ? 20 : 12));
    if (!t.timescale) t.timescale = 1000;
    t.lang = (uint16_t)rd16(mdhd.p + (wide ? 32 : 20));

    if (!findBox(stbl, "stsd", stsd)) return;
    t.stsd.assign(stsd.start, stsd.end());
    parseStsd(t);

    int64_t zero = parseEdits(t, trak, movieScale);
    parseSampleTables(t, stbl);
    for (auto& s : t.samples) { s.dts -= zero; s.pts -= zero; }
    m.tracks.push_back(std::move(t));
    zeros.push_back(zero);
}

// ---------------------------------------------------------------- fragments

struct Trex { uint32_t id, desc, dur, size, flags; };

// next: for each track the media time its next sample starts at
inline void parseMoof(Movie& m, const Bytes& moof, int64_t moofOff, const std::vector<Trex>& defaults, const std::vector<int64_t>& zeros, std::vector<int64_t>& next) {
    eachBox(moof.data(), moof.data() + moof.size(), [&](const Box& traf) {
        Box b;
        if (traf.type != fcc("traf") || !findBox(traf, "tfhd", b) || b.n < 8) return;
        const uint8_t* q = b.p + 8, * end = b.end();
        auto u32 = [&]() -> uint32_t { if (end - q < 4) return 0; q += 4; return rd32(q - 4); };

        uint32_t flags = rd32(b.p) & 0xffffff, id = rd32(b.p + 4);
        int ti = -1;
        for (int i = 0; i < (int)m.tracks.size(); i++) if (m.tracks[i].id == id) ti = i;
        if (ti < 0) return;
        Track& t = m.tracks[ti];
        Trex d = { id, 1, 0, 0, 0 };
        for (auto& x : defaults) if (x.id == id) d = x;
        int64_t base = moofOff;
        if (flags & 0x01) { uint64_t hi = u32(); base = (int64_t)(hi << 32 | u32()); }
        if (flags & 0x02) d.desc = u32();
        if (flags & 0x08) d.dur = u32();
        if (flags & 0x10) d.size = u32();
        if (flags & 0x20) d.flags = u32();
        if (findBox(traf, "tfdt", b) && b.n >= 8) next[ti] = b.p[0] == 1 && b.n >= 12 ? (int64_t)rd64(b.p + 4) : rd32(b.p + 4);

        int64_t off = base;
        eachBox(traf.p, traf.end(), [&](const Box& trun) {
            if (trun.type != fcc("trun") || trun.n < 8) return;
            uint32_t has = rd32(trun.p) & 0xffffff, n = rd32(trun.p + 4);
            q = trun.p + 8;
            end = trun.end();
            if (has & 1) off = base + (int32_t)u32();
            uint32_t firstFlags = has & 4 ? u32() : d.flags;
            size_t entry = 4 * (!!(has & 0x100) + !!(has & 0x200) + !!(has & 0x400) + !!(has & 0x800));
            if (entry) n = (uint32_t)std::min<size_t>(n, (end - q) / entry);
            else if (n > 10000000) return;
            for (uint32_t i = 0; i < n; i++) {
                uint32_t dur = has & 0x100 ? u32() : d.dur;
                uint32_t size = has & 0x200 ? u32() : d.size;
                uint32_t sampleFlags = has & 0x400 ? u32() : i ? d.flags : firstFlags;
                int32_t late = has & 0x800 ? (int32_t)u32() : 0;
                uint32_t units = t.bytesPerPacket && t.unitsPerPacket == 1 ? std::max(1u, size / t.bytesPerPacket) : 1;
                int64_t dts = next[ti] - zeros[ti];
                t.samples.push_back({ off, dts, dts + late, size, dur, units, (uint16_t)d.desc, t.type == 'a' || !(sampleFlags & 0x10000) });
                off += size;
                next[ti] += dur;
            }
        });
    });
}

// ---------------------------------------------------------------- the file

inline bool readMp4(Movie& m) {
    struct Moof { int64_t body, start; size_t n; };
    std::vector<Moof> moofs;
    Bytes moov;
    for (int64_t at = 0; at + 8 <= m.file.size;) {
        uint8_t h[16];
        if (!m.file.read(at, h, 8)) break;
        uint64_t size = rd32(h);
        int header = 8;
        uint32_t type = rd32(h + 4);
        if (size == 1) {
            if (!m.file.read(at, h, 16)) break;
            size = rd64(h + 8);
            header = 16;
        }
        if (size == 0) size = m.file.size - at;
        if (size < (uint64_t)header || size > (uint64_t)(m.file.size - at)) break;
        if (size < (1u << 30)) {
            size_t n = (size_t)size - header;
            if (type == fcc("moov")) { moov.resize(n); if (!m.file.read(at + header, moov.data(), n)) moov.clear(); }
            if (type == fcc("ftyp")) { m.ftyp.resize((size_t)size); m.file.read(at, m.ftyp.data(), m.ftyp.size()); }
            if (type == fcc("moof")) moofs.push_back({ at + header, at, n });
        }
        at += size;
    }
    if (moov.empty()) { m.err = L"This file has no index (moov). The recording was probably cut off."; return false; }

    Box all, b;
    all.p = moov.data();
    all.n = moov.size();
    if (findBox(all, "cmov", b)) { m.err = L"Compressed QuickTime headers are not supported."; return false; }
    uint32_t movieScale = 1000;
    if (findBox(all, "mvhd", b) && b.n >= 28) {
        bool wide = b.p[0] == 1;
        movieScale = rd32(b.p + (wide ? 20 : 12));
        if (!movieScale) movieScale = 1000;
        m.created = wide ? rd64(b.p + 4) : rd32(b.p + 4);
    }
    std::vector<int64_t> zeros;
    std::vector<Trex> defaults;
    eachBox(all.p, all.end(), [&](const Box& c) {
        if (c.type == fcc("trak")) parseTrak(m, c, movieScale, zeros);
        if (c.type == fcc("mvex")) eachBox(c.p, c.end(), [&](const Box& x) {
            if (x.type == fcc("trex") && x.n >= 24) defaults.push_back({ rd32(x.p + 4), rd32(x.p + 8), rd32(x.p + 12), rd32(x.p + 16), rd32(x.p + 20) });
        });
    });
    if (defaults.empty() || moofs.empty()) return true;

    std::vector<int64_t> next;
    for (size_t i = 0; i < m.tracks.size(); i++) {
        auto& s = m.tracks[i].samples;
        next.push_back(s.empty() ? 0 : s.back().dts + s.back().dur + zeros[i]);
    }
    for (auto& f : moofs) {
        Bytes body(f.n);
        if (m.file.read(f.body, body.data(), f.n)) parseMoof(m, body, f.start, defaults, zeros, next);
    }
    // the edit of a fragmented file often only covers the part known when it was written
    for (auto& t : m.tracks) t.endPts = INT64_MAX;
    return true;
}
