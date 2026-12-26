// Reads mkv and webm, and describes their tracks the way an mp4 would, so they can be cut into one.
#pragma once
#include "mp4.h"

// EBML numbers: the leading zero bits of the first byte say how many bytes follow. 0 = not a number
inline int ebmlLength(uint8_t first) {
    for (int n = 1; n <= 8; n++) if (first & (0x100 >> n)) return n;
    return 0;
}

// walks through the file, reading a little ahead
struct MkvReader {
    const InFile& f;
    int64_t at = 0, bufAt = 0;
    size_t have = 0;
    Bytes buf;

    MkvReader(const InFile& f) : f(f), buf(16384) {}

    bool peek(int64_t from, void* d, size_t n) {
        if (from < bufAt || from + (int64_t)n > bufAt + (int64_t)have) {
            if (from >= f.size) return false;
            have = (size_t)std::min<int64_t>(buf.size(), f.size - from);
            bufAt = from;
            if (!f.read(from, buf.data(), have)) have = 0;
            if (have < n) return false;
        }
        memcpy(d, buf.data() + (from - bufAt), n);
        return true;
    }
    bool get(void* d, size_t n) {
        if (!peek(at, d, n)) return false;
        at += n;
        return true;
    }
    bool id(uint32_t& v) {
        uint8_t d[8];
        if (!peek(at, d, 1)) return false;
        int n = ebmlLength(d[0]);
        if (!n || n > 4 || !get(d, n)) return false;
        v = 0;
        for (int i = 0; i < n; i++) v = v << 8 | d[i];
        return true;
    }
    // returns how many bytes the number took, 0 on failure. Unknown sizes come back as -1
    int num(int64_t& v) {
        uint8_t d[8];
        if (!peek(at, d, 1)) return 0;
        int n = ebmlLength(d[0]);
        if (!n || !get(d, n)) return 0;
        uint64_t x = d[0] & (0xff >> n);
        bool ones = x == (uint64_t)(0xff >> n);
        for (int i = 1; i < n; i++) { x = x << 8 | d[i]; ones = ones && d[i] == 0xff; }
        v = ones ? -1 : (int64_t)x;
        return n;
    }
};

struct MkvTrack {
    uint64_t num = 0, type = 0, frameNs = 0, delayNs = 0, w = 0, h = 0, shownW = 0, shownH = 0, shownUnit = 0, channels = 1, bits = 0;
    double rate = 8000;
    std::string codec, lang = "eng";
    Bytes setup;
    bool encoded = false, hasColor = false, fullRange = false;
    int primaries = 2, transfer = 2, matrix = 2;

    struct Block { int64_t off; int64_t ns; uint32_t size; uint8_t head[2]; bool key, first; };     // first: not from the middle of a lace
    std::vector<Block> blocks;
};

inline void parseMkvTrack(MkvTrack& t, const uint8_t* p, const uint8_t* end);

// elements that are already in memory: calls f(id, body, size)
template <class F> void eachElement(const uint8_t* p, const uint8_t* end, F f) {
    while (p < end) {
        int n = ebmlLength(*p);
        if (!n || n > 4 || end - p < n + 1) return;
        uint32_t id = 0;
        while (n--) id = id << 8 | *p++;
        n = ebmlLength(*p);
        if (!n || end - p < n) return;
        uint64_t size = *p++ & (0xff >> n);
        while (--n) size = size << 8 | *p++;
        if (size > (uint64_t)(end - p)) return;
        f(id, p, (size_t)size);
        p += size;
    }
}

inline void parseMkvTrack(MkvTrack& t, const uint8_t* p, const uint8_t* end) {
    eachElement(p, end, [&](uint32_t id, const uint8_t* d, size_t n) {
        uint64_t u = 0;
        if (n <= 8) for (size_t i = 0; i < n; i++) u = u << 8 | d[i];
        auto text = [&] { std::string s((const char*)d, n); while (!s.empty() && !s.back()) s.pop_back(); return s; };
        switch (id) {
        case 0xD7: t.num = u; break;
        case 0x83: t.type = u; break;
        case 0x86: t.codec = text(); break;
        case 0x22B59C: t.lang = text(); break;
        case 0x63A2: t.setup.assign(d, d + n); break;
        case 0x23E383: t.frameNs = u; break;
        case 0x56AA: t.delayNs = u; break;
        case 0x6D80: t.encoded = true; break;
        case 0xB0: t.w = u; break;
        case 0xBA: t.h = u; break;
        case 0x54B0: t.shownW = u; break;
        case 0x54BA: t.shownH = u; break;
        case 0x54B2: t.shownUnit = u; break;
        case 0x55B1: t.matrix = (int)u; t.hasColor = true; break;
        case 0x55BA: t.transfer = (int)u; t.hasColor = true; break;
        case 0x55BB: t.primaries = (int)u; t.hasColor = true; break;
        case 0x55B9: t.fullRange = u == 2; t.hasColor = true; break;
        case 0x9F: t.channels = u; break;
        case 0x6264: t.bits = u; break;
        case 0xB5:
            if (n == 4) { uint32_t x = (uint32_t)u; float f; memcpy(&f, &x, 4); t.rate = f; }
            if (n == 8) memcpy(&t.rate, &u, 8);
            break;
        case 0xE0: case 0xE1: case 0x55B0: parseMkvTrack(t, d, d + n); break;   // video, audio, color: step inside
        }
    });
}

// ---------------------------------------------------------------- sample entries

inline void writeEsds(Out& o, int objectType, const Bytes& config) {
    o.fullBox("esds", 0, [&] {
        int inner = config.empty() ? 0 : 5 + (int)config.size();
        auto tag = [&](int t, int n) { o.u8(t); o.u8(0x80); o.u8(0x80); o.u8(0x80 | n >> 7); o.u8(n & 127); };
        tag(3, 3 + 5 + 13 + inner + 6);
        o.u16(0); o.u8(0);
        tag(4, 13 + inner);
        o.u8(objectType); o.u8(0x15); o.zero(11);
        if (inner) { tag(5, (int)config.size()); o.put(config); }
        tag(6, 1);
        o.u8(2);
    });
}

inline bool mkvVideoEntry(Out& o, Track& t, MkvTrack& k, const uint8_t* head) {
    uint32_t entry = 0, config = 0;
    if (k.codec == "V_MPEG4/ISO/AVC") { entry = fcc("avc1"); config = fcc("avcC"); }
    if (k.codec == "V_MPEGH/ISO/HEVC") { entry = fcc("hvc1"); config = fcc("hvcC"); }
    if (k.codec == "V_AV1") { entry = fcc("av01"); config = fcc("av1C"); }
    if (k.codec == "V_VP9") { entry = fcc("vp09"); config = fcc("vpcC"); }
    bool vp9 = entry == fcc("vp09");
    if (!entry || (k.setup.empty() && !vp9)) return false;

    if (k.shownUnit > 2 || !k.shownW || !k.shownH) { k.shownW = k.w; k.shownH = k.h; }
    double aspect = (double)k.shownW * k.h / ((double)k.shownH * k.w);
    t.shownW = (uint32_t)llround(k.w * aspect * 65536);
    t.shownH = (uint32_t)k.h << 16;

    o.box(entry, [&] {
        o.zero(6); o.u16(1); o.zero(16);
        o.u16((uint32_t)k.w); o.u16((uint32_t)k.h);
        o.u32(0x480000); o.u32(0x480000); o.u32(0); o.u16(1); o.zero(32); o.u16(24); o.u16(0xffff);
        o.box(config, [&] {
            if (!vp9) { o.put(k.setup); return; }
            // VP9 has no setup data, the profile is in the first bytes of the first frame
            int profile = (head[0] >> 5 & 1) | (head[0] >> 4 & 1) << 1, depth = 8;
            if (profile >= 2) depth = (profile == 3 ? head[4] >> 6 & 1 : head[4] >> 7) ? 12 : 10;
            o.u32(0x01000000);
            o.u8(profile); o.u8(k.h > 1100 ? 51 : 41); o.u8(depth << 4 | (profile & 1 ? 3 : 1) << 1 | (int)k.fullRange);
            o.u8(k.primaries); o.u8(k.transfer); o.u8(k.matrix); o.u16(0);
        });
        if (k.hasColor) o.box("colr", [&] { o.type("nclx"); o.u16(k.primaries); o.u16(k.transfer); o.u16(k.matrix); o.u8(k.fullRange << 7); });
        if (fabs(aspect - 1) > 1e-3) o.box("pasp", [&] { o.u32((uint32_t)(k.shownW * k.h)); o.u32((uint32_t)(k.shownH * k.w)); });
    });
    return true;
}

// packet: how many audio samples every packet has, 0 = it varies
inline bool mkvAudioEntry(Out& o, Track& t, MkvTrack& k, const uint8_t* head, int& packet) {
    const std::string& c = k.codec;
    int rate = (int)llround(k.rate), bits = (int)k.bits;
    uint32_t entry = 0;
    if (c.compare(0, 5, "A_AAC") == 0 && !k.setup.empty()) { entry = fcc("mp4a"); packet = 1024; }
    else if (c == "A_MPEG/L3") { entry = fcc("mp4a"); packet = rate >= 32000 ? 1152 : 576; }
    else if (c == "A_OPUS" && k.setup.size() >= 19) { entry = fcc("Opus"); rate = 48000; }
    else if (c == "A_FLAC" && k.setup.size() > 4) entry = fcc("fLaC");
    else if (c == "A_AC3") { entry = fcc("ac-3"); packet = 1536; }
    else if (c == "A_PCM/INT/LIT" || c == "A_PCM/INT/BIG") entry = fcc("ipcm");
    else if (c == "A_PCM/FLOAT/IEEE") entry = fcc("fpcm");
    else return false;
    bool pcm = entry == fcc("ipcm") || entry == fcc("fpcm");

    t.timescale = rate;
    o.box(entry, [&] {
        o.zero(6); o.u16(1); o.zero(8);
        o.u16((uint32_t)k.channels); o.u16(pcm ? bits : 16); o.u32(0); o.u32(rate < 65536 ? (uint32_t)rate << 16 : 0);
        switch (entry) {
        case fcc("mp4a"):
            if (packet == 1024) writeEsds(o, 0x40, k.setup);
            else writeEsds(o, rate >= 32000 ? 0x6B : 0x69, {});
            break;
        case fcc("Opus"):           // OpusHead, but big-endian
            o.box("dOps", [&] {
                const uint8_t* q = k.setup.data();
                o.u8(0);
                for (int i : { 9, 11, 10, 15, 14, 13, 12, 17, 16 }) o.u8(q[i]);
                o.put(q + 18, k.setup.size() - 18);
            });
            break;
        case fcc("fLaC"): o.fullBox("dfLa", 0, [&] { o.put(k.setup.data() + 4, k.setup.size() - 4); }); break;
        case fcc("ac-3"):           // everything about it is in the first packet's header
            o.box("dac3", [&] {
                int fscod = head[4] >> 6, frame = head[4] & 63, bsid = head[5] >> 3, bsmod = head[5] & 7, acmod = head[6] >> 5, bit = 3;
                if ((acmod & 1) && acmod != 1) bit += 2;
                if (acmod & 4) bit += 2;
                if (acmod == 2) bit += 2;
                int lfe = (head[6] << 8 | head[7]) >> (15 - bit) & 1;
                uint32_t v = fscod << 22 | bsid << 17 | bsmod << 14 | acmod << 11 | lfe << 10 | (frame >> 1) << 5;
                o.u8(v >> 16); o.u16(v);
            });
            break;
        default: o.fullBox("pcmC", 0, [&] { o.u8(c == "A_PCM/INT/BIG" ? 0 : 1); o.u8(bits); }); break;
        }
    });
    if (pcm) t.bytesPerPacket = t.unitSize = (uint32_t)(k.channels * bits / 8);
    return true;
}

// ---------------------------------------------------------------- times

// mkv times are rounded to milliseconds. If they sit on a regular frame rate, they are put back on it exactly
inline void mkvVideoTimes(Track& t, const MkvTrack& k) {
    int64_t t0 = INT64_MAX;
    for (auto& b : k.blocks) t0 = std::min(t0, b.ns);
    uint32_t num = 0, den = 1;      // frames per second
    if (k.frameNs) {
        double fps = 1e9 / k.frameNs, whole = floor(fps + 0.5);
        if (whole >= 1 && fabs(fps - whole) < 1e-4 * fps) num = (uint32_t)whole;
        else if (whole >= 1 && fabs(fps * 1.001 - whole) < 1e-4 * fps) { num = (uint32_t)whole * 1000; den = 1001; }
        for (auto& b : k.blocks) {
            if (!num) break;
            double x = (b.ns - t0) * 1e-9 * num / den;
            if (fabs(x - floor(x + .5)) * den / num > 0.0012) num = 0;
        }
    }
    t.timescale = 90000;
    if (num) {
        int mul = 1;
        if (den == 1) while (num * mul < 10000) mul *= 2;
        t.timescale = num * mul;
        den *= mul;
    }
    double perNs = 1e-9 * t.timescale;
    uint32_t dur = num ? den : k.frameNs ? (uint32_t)llround(k.frameNs * perNs) : t.timescale / 30;
    std::vector<int64_t> times;
    t.samples.reserve(k.blocks.size());
    for (auto& b : k.blocks) {
        int64_t pts = num ? (int64_t)floor((b.ns - t0) * perNs / den + .5) * den + llround(t0 * perNs) : llround(b.ns * perNs);
        t.samples.push_back({ b.off, 0, pts, b.size, dur, 1, 1, b.key });
        times.push_back(pts);
    }
    // decode times: the show times in rising order
    std::sort(times.begin(), times.end());
    for (size_t i = 0; i < times.size(); i++) t.samples[i].dts = times[i];
}

inline uint32_t opusDuration(const uint8_t* p, size_t n) {
    if (!n) return 960;
    static const int silk[] = { 480, 960, 1920, 2880 }, celt[] = { 120, 240, 480, 960 };
    int config = p[0] >> 3, code = p[0] & 3;
    int frame = config < 12 ? silk[config & 3] : config < 16 ? silk[config & 1] : celt[config & 3];
    int count = code == 0 ? 1 : code < 3 ? 2 : n > 1 ? p[1] & 63 : 1;
    return frame * count;
}

inline void mkvAudioTimes(Track& t, const MkvTrack& k, int packet) {
    bool opus = k.codec == "A_OPUS";
    double perNs = 1e-9 * t.timescale;
    int64_t follow = 0;             // where the next packet starts if there is no gap
    t.samples.reserve(k.blocks.size());
    for (size_t i = 0; i < k.blocks.size(); i++) {
        auto& b = k.blocks[i];
        uint32_t units = 1, dur = packet;
        if (t.bytesPerPacket) dur = units = b.size / t.bytesPerPacket;
        else if (opus) dur = opusDuration(b.head, b.size);
        else if (!packet) {
            if (k.frameNs) dur = (uint32_t)llround(k.frameNs * perNs);
            else if (i + 1 < k.blocks.size()) dur = (uint32_t)std::max<int64_t>(1, llround((k.blocks[i + 1].ns - b.ns) * perNs));
            else dur = t.samples.empty() ? 1024 : t.samples.back().dur;
        }
        if (!units) continue;
        int64_t pts = llround((b.ns - (double)k.delayNs) * perNs);
        if (!t.samples.empty() && (!b.first || llabs(pts - follow) < t.timescale / 200)) pts = follow;
        t.samples.push_back({ b.off, pts, pts, b.size, dur, units, 1, true });
        follow = pts + dur;
    }
}

// ---------------------------------------------------------------- the file

inline bool addMkvTrack(Movie& m, MkvTrack& k) {
    if (k.blocks.empty()) return true;
    if (k.encoded) { m.err = L"This mkv has compressed or encrypted tracks, which are not supported."; return false; }
    Track t;
    t.type = k.type == 1 ? 'v' : 'a';
    t.id = (uint32_t)k.num;
    if (k.lang.size() == 3) t.lang = (uint16_t)((k.lang[0] & 31) << 10 | (k.lang[1] & 31) << 5 | (k.lang[2] & 31));
    wr32(t.matrix, 0x10000);
    wr32(t.matrix + 16, 0x10000);
    wr32(t.matrix + 32, 0x40000000);
    Out hdlr;
    hdlr.fullBox("hdlr", 0, [&] { hdlr.u32(0); if (t.type == 'v') hdlr.type("vide"); else hdlr.type("soun"); hdlr.zero(13); });
    t.hdlr = hdlr.b;

    uint8_t head[16] = {};
    m.file.read(k.blocks[0].off, head, std::min<size_t>(16, k.blocks[0].size));
    int packet = 0;
    bool known = false;
    Out stsd;
    stsd.fullBox("stsd", 0, [&] {
        stsd.u32(1);
        known = t.type == 'v' ? mkvVideoEntry(stsd, t, k, head) : mkvAudioEntry(stsd, t, k, head, packet);
    });
    if (!known) {
        m.err = (t.type == 'v' ? L"This video codec can't be cut here: " : L"This audio codec can't be cut here: ") + std::wstring(k.codec.begin(), k.codec.end());
        return false;
    }
    if (packet == 0 && k.codec.compare(0, 6, "A_PCM/") == 0 && !t.bytesPerPacket) { m.err = L"Broken PCM track."; return false; }
    t.stsd = stsd.b;
    parseStsd(t);
    if (t.type == 'v') mkvVideoTimes(t, k); else mkvAudioTimes(t, k, packet);
    m.tracks.push_back(std::move(t));
    return true;
}

// One block can hold several frames ("lacing"). Leaves r after the lacing header, gives the size of every frame
inline bool readLace(MkvReader& r, int kind, int64_t end, std::vector<int64_t>& sizes) {
    sizes.clear();
    if (!kind) { sizes.push_back(end - r.at); return true; }
    uint8_t c;
    if (!r.get(&c, 1)) return false;
    int count = c + 1;
    int64_t sum = 0;
    if (kind == 2) sizes.assign(count - 1, (end - r.at) / count);       // all the same
    else for (int i = 0; i < count - 1; i++) {
        int64_t s = 0;
        if (kind == 1) {            // Xiph: bytes that add up, 255 = there is more
            do { if (!r.get(&c, 1)) return false; s += c; } while (c == 255);
        } else {                    // EBML: the first as it is, then differences
            int n = r.num(s);
            if (!n) return false;
            if (i) s += sizes.back() - (((int64_t)1 << (7 * n - 1)) - 1);
            if (s < 0) return false;
        }
        sizes.push_back(s);
    }
    for (int64_t s : sizes) sum += s;
    sizes.push_back(end - r.at - sum);
    return sizes.back() >= 0;
}

inline bool readMkv(Movie& m) {
    m.mkv = true;
    MkvReader r(m.file);
    std::vector<MkvTrack> tracks;
    std::vector<int64_t> sizes;
    uint64_t scale = 1000000;       // nanoseconds per tick
    int64_t cluster = 0, size;
    uint32_t id;
    MkvTrack* last = 0;             // track of the latest block, and how many frames that block had
    size_t lastFrames = 0;
    while (r.id(id) && r.num(size)) {
        // Segment, Info, Cluster and BlockGroup are simply walked into, so files with unknown sizes work too
        if (id == 0x18538067 || id == 0x1549A966 || id == 0x1F43B675 || id == 0xA0) continue;
        int64_t end = r.at + size;
        if (size < 0 || end > m.file.size) break;
        auto number = [&] {
            uint8_t d[8];
            uint64_t v = 0;
            if (size <= 8 && r.get(d, (size_t)size)) for (int i = 0; i < size; i++) v = v << 8 | d[i];
            return v;
        };
        switch (id) {
        case 0x2AD7B1: scale = number(); if (!scale) scale = 1000000; break;
        case 0xE7: cluster = (int64_t)number(); break;
        case 0xFB:                  // refers to another frame, so it is no key frame
            if (last) for (size_t i = last->blocks.size() - lastFrames; i < last->blocks.size(); i++) last->blocks[i].key = false;
            break;
        case 0x1654AE6B: {          // Tracks
            if (size >= (64 << 20) || !tracks.empty()) break;
            Bytes d((size_t)size);
            if (!m.file.read(r.at, d.data(), d.size())) break;
            eachElement(d.data(), d.data() + d.size(), [&](uint32_t e, const uint8_t* p, size_t n) {
                if (e != 0xAE) return;
                tracks.emplace_back();
                parseMkvTrack(tracks.back(), p, p + n);
            });
            break;
        }
        case 0xA3: case 0xA1: {     // SimpleBlock, Block
            int64_t num;
            uint8_t h[3];
            last = 0;
            if (!r.num(num) || !r.get(h, 3)) break;
            for (auto& t : tracks) if ((int64_t)t.num == num && (t.type == 1 || t.type == 2)) last = &t;
            if (!last) break;
            lastFrames = 0;
            if (!readLace(r, h[2] >> 1 & 3, end, sizes)) break;
            int64_t ns = (cluster + (int16_t)(h[0] << 8 | h[1])) * (int64_t)scale, off = r.at;
            for (int64_t s : sizes) {
                MkvTrack::Block b = { off, ns, (uint32_t)s, {}, id == 0xA1 || (h[2] & 0x80), !lastFrames++ };
                if (last->type == 2) r.peek(off, b.head, (size_t)std::min<int64_t>(2, s));      // Opus says there how long it plays
                last->blocks.push_back(b);
                off += s;
            }
            break;
        }
        }
        r.at = end;
    }
    for (auto& t : tracks) if ((t.type == 1 || t.type == 2) && !addMkvTrack(m, t)) return false;
    Out o;
    o.box("ftyp", [&] { o.type("isom"); o.u32(512); o.put("isomiso2mp41", 12); });
    m.ftyp = o.b;
    return true;
}
