// Reads mp4 / mov (also fragmented) and mkv / webm into plain sample lists, and writes a cut of them as mp4 / mov.
// Nothing here ever touches the compressed data: samples are copied byte for byte.
#pragma once
#include <windows.h>
#include <cstdint>
#include <cstring>
#include <string>
#include <vector>
#include <algorithm>
#include <atomic>
#include <cmath>

typedef std::vector<uint8_t> Bytes;

inline uint32_t fcc(const char* s) { return (uint32_t)(uint8_t)s[0] << 24 | (uint32_t)(uint8_t)s[1] << 16 | (uint32_t)(uint8_t)s[2] << 8 | (uint8_t)s[3]; }
inline uint32_t rd16(const uint8_t* p) { return p[0] << 8 | p[1]; }
inline uint32_t rd32(const uint8_t* p) { return (uint32_t)p[0] << 24 | p[1] << 16 | p[2] << 8 | p[3]; }
inline uint64_t rd64(const uint8_t* p) { return (uint64_t)rd32(p) << 32 | rd32(p + 4); }

struct InFile {
    HANDLE h = INVALID_HANDLE_VALUE;
    int64_t size = 0;
    ~InFile() { close(); }
    void close() { if (h != INVALID_HANDLE_VALUE) CloseHandle(h); h = INVALID_HANDLE_VALUE; }
    bool open(const std::wstring& p) {
        close();
        h = CreateFileW(p.c_str(), GENERIC_READ, FILE_SHARE_READ | FILE_SHARE_WRITE | FILE_SHARE_DELETE, 0, OPEN_EXISTING, 0, 0);
        if (h == INVALID_HANDLE_VALUE) return false;
        LARGE_INTEGER s; GetFileSizeEx(h, &s); size = s.QuadPart;
        return true;
    }
    // positioned read, safe from several threads at once
    bool read(int64_t off, void* dst, size_t n) const {
        if (off < 0 || (int64_t)n > size || off > size - (int64_t)n) return false;
        uint8_t* d = (uint8_t*)dst;
        while (n) {
            OVERLAPPED o = {}; o.Offset = (DWORD)off; o.OffsetHigh = (DWORD)(off >> 32);
            DWORD want = (DWORD)std::min<size_t>(n, 16 << 20), got = 0;
            if (!ReadFile(h, d, want, &got, &o) || !got) return false;
            d += got; off += got; n -= got;
        }
        return true;
    }
};

struct Sample {
    int64_t off, dts, pts;      // times in track ticks; pts 0 = the first moment the player shows
    uint32_t size, dur, units;  // units: how many container "samples" this entry stands for (raw audio is grouped)
    uint16_t desc;
    bool key;
};

struct Track {
    char type = 0;              // 'v' or 'a'
    uint32_t id = 0, ts = 1000;
    uint32_t tkFlags = 3, w1616 = 0, h1616 = 0;
    uint16_t lang = 0x55c4, altGroup = 0;
    uint8_t matrix[36] = {};
    Bytes stsd, hdlr;           // whole boxes, copied as they are
    std::vector<Sample> s;
    uint32_t upp = 1, stszUnit = 0;     // raw audio: container samples per packet, and the size to write into stsz
    uint32_t bpp = 0;                   // raw audio: bytes per packet (0 = ordinary compressed track)
    int64_t endPts = INT64_MAX;
    // what the preview decoder needs
    uint32_t codec = 0;         // fourcc of the sample entry
    Bytes extra;                // avcC / hvcC / av1C body, AudioSpecificConfig, OpusHead, fLaC blocks
    int width = 0, height = 0, channels = 0, rate = 0, bits = 0, oti = 0, pcmFlags = 0;
    // presentation order, video only
    std::vector<uint32_t> ord;
    int vis0 = 0, visN = 0;
    std::vector<std::pair<int64_t, int64_t>> parts;     // files joined from several clips: the shown stretches, in order
    double sec(int64_t t) const { return (double)t / ts; }
};

struct Movie {
    std::wstring path;
    InFile f;
    std::vector<Track> tracks;
    int v = -1, a = -1;         // the video track and the audio track that is heard in the preview
    Bytes ftyp;
    uint64_t created = 0;
    bool mkv = false;
    std::wstring err;
    std::vector<std::pair<int, int>> parts; std::vector<int64_t> partEnd;       // the same as frames, first and last, and when the last one ends

    const Track& vt() const { return tracks[v]; }
    int frames() const { return v < 0 ? 0 : tracks[v].visN; }
    const Sample& frame(int i) const { const Track& t = tracks[v]; return t.s[t.ord[t.vis0 + i]]; }
    int64_t frameEnd(int i) const {
        const Track& t = tracks[v]; int k = t.vis0 + i;
        int64_t e = k + 1 < (int)t.ord.size() ? t.s[t.ord[k + 1]].pts : t.s[t.ord[k]].pts + std::max<uint32_t>(1, t.s[t.ord[k]].dur);
        for (size_t q = 0; q < parts.size(); q++) if (parts[q].second == i) e = std::min(e, partEnd[q]);    // what follows a joined clip's last frame is padding
        return std::min(e, t.endPts);
    }
    double endTime(int i) const { return vt().sec(frameEnd(i)); }
    double timeOf(int i) const { return i >= frames() ? vt().sec(frameEnd(frames() - 1)) : vt().sec(frame(i).pts); }
    int frameAt(double sec) const {
        int lo = 0, hi = frames() - 1; int64_t t = (int64_t)floor(sec * vt().ts + 1e-3);
        while (lo < hi) { int m = (lo + hi + 1) / 2; if (frame(m).pts <= t) lo = m; else hi = m - 1; }
        return lo;
    }
};

// ---------------------------------------------------------------- mp4 / mov in

struct Box { uint32_t type; const uint8_t* p; size_t n; const uint8_t* start; size_t full; };

inline bool nextBox(const uint8_t*& p, const uint8_t* e, Box& b) {
    if (e - p < 8) return false;
    uint64_t sz = rd32(p); size_t hd = 8;
    b.type = rd32(p + 4);
    if (sz == 1) { if (e - p < 16) return false; sz = rd64(p + 8); hd = 16; }
    if (sz == 0) sz = e - p;
    if (sz < hd || sz > (uint64_t)(e - p)) return false;
    b.start = p; b.full = (size_t)sz; b.p = p + hd; b.n = (size_t)sz - hd;
    p += sz;
    return true;
}
inline bool findBox(const uint8_t* p, size_t n, const char* t, Box& b) {
    const uint8_t* e = p + n;
    while (nextBox(p, e, b)) if (b.type == fcc(t)) return true;
    return false;
}

inline void parseEsds(Track& t, const uint8_t* p, size_t n) {
    const uint8_t* e = p + n; p += 4;
    while (p < e) {
        int tag = *p++; uint32_t len = 0;
        for (int i = 0; i < 4 && p < e; i++) { uint8_t c = *p++; len = len << 7 | (c & 127); if (!(c & 128)) break; }
        if (tag == 3) {
            if (e - p < 3) return;
            int fl = p[2]; p += 3;
            if (fl & 0x80) p += 2;
            if (fl & 0x40) { if (p >= e) return; p += 1 + *p; }
            if (fl & 0x20) p += 2;
        } else if (tag == 4) { if (e - p < 13) return; t.oti = p[0]; p += 13; }
        else if (tag == 5) { if (len > (uint32_t)(e - p)) return; t.extra.assign(p, p + len); return; }
        else return;
    }
}

inline void parseAudioChildren(Track& t, const uint8_t* p, const uint8_t* e) {
    Box b;
    while (nextBox(p, e, b)) {
        if (b.type == fcc("esds")) parseEsds(t, b.p, b.n);
        else if (b.type == fcc("wave")) parseAudioChildren(t, b.p, b.p + b.n);
        else if (b.type == fcc("dfLa") && b.n > 4) { t.extra = { 'f', 'L', 'a', 'C' }; t.extra.insert(t.extra.end(), b.p + 4, b.p + b.n); }
        else if (b.type == fcc("dOps") && b.n >= 11) {
            const uint8_t* q = b.p;
            t.extra = { 'O','p','u','s','H','e','a','d', 1, q[1], q[3], q[2], q[7], q[6], q[5], q[4], q[9], q[8] };
            t.extra.insert(t.extra.end(), q + 10, q + b.n);
        }
        else if (b.type == fcc("pcmC") && b.n >= 6) { t.bits = b.p[5]; if (b.p[4] & 1) t.pcmFlags |= 1; }
        else if (b.type == fcc("enda") && b.n >= 2) { if (b.p[1]) t.pcmFlags |= 1; }
    }
}

// pcmFlags: 1 little endian, 2 float
inline void parseStsd(Track& t) {
    if (t.stsd.size() < 24) return;
    const uint8_t* p = t.stsd.data() + 16, * e = t.stsd.data() + t.stsd.size();
    Box b; if (!nextBox(p, e, b)) return;
    t.codec = b.type;
    if (t.type == 'v') {
        if (b.n < 78) return;
        t.width = rd16(b.p + 24); t.height = rd16(b.p + 26);
        const uint8_t* q = b.p + 78, * qe = b.p + b.n; Box c;
        while (nextBox(q, qe, c))
            if (c.type == fcc("avcC") || c.type == fcc("hvcC") || c.type == fcc("av1C") || c.type == fcc("vpcC")) t.extra.assign(c.p, c.p + c.n);
        return;
    }
    if (b.n < 28) return;
    int ver = rd16(b.p + 8);
    t.channels = rd16(b.p + 16); t.bits = rd16(b.p + 18); t.rate = rd16(b.p + 24);
    size_t at = 28;
    if (ver == 1 && b.n >= 44) { t.upp = std::max(1u, rd32(b.p + 28)); t.bpp = rd32(b.p + 36); at = 44; }
    if (ver == 2 && b.n >= 64) {
        uint64_t r = rd64(b.p + 32); double d; memcpy(&d, &r, 8); t.rate = (int)d;
        t.channels = rd32(b.p + 40); t.bits = rd32(b.p + 48);
        int fl = rd32(b.p + 52); if (fl & 1) t.pcmFlags |= 2; if (!(fl & 2)) t.pcmFlags |= 1;
        at = 64;
    }
    if (t.codec == fcc("sowt")) t.pcmFlags |= 1;
    if (t.codec == fcc("in24")) t.bits = 24;
    if (t.codec == fcc("in32")) t.bits = 32;
    if (t.codec == fcc("fl32")) { t.bits = 32; t.pcmFlags |= 2; }
    if (t.codec == fcc("fpcm")) t.pcmFlags |= 2;
    if (at < b.n) parseAudioChildren(t, b.p + at, b.p + b.n);
}

struct Trex { uint32_t id, desc, dur, size, flags; };

inline bool parseTrak(Movie& m, const Box& trak, uint32_t movieTs, std::vector<int64_t>& zeros) {
    Track t; Box b, mdia, minf, stbl;
    if (!findBox(trak.p, trak.n, "mdia", mdia) || !findBox(mdia.p, mdia.n, "minf", minf) || !findBox(minf.p, minf.n, "stbl", stbl)) return true;
    if (!findBox(mdia.p, mdia.n, "hdlr", b) || b.n < 12) return true;
    uint32_t kind = rd32(b.p + 8);
    t.type = kind == fcc("vide") ? 'v' : kind == fcc("soun") ? 'a' : 0;
    if (!t.type) return true;
    t.hdlr.assign(b.start, b.start + b.full);
    if (!findBox(trak.p, trak.n, "tkhd", b) || b.n < 84) return true;
    t.tkFlags = rd32(b.p) & 0xffffff;
    size_t x = b.p[0] == 1 ? 12 : 0;
    if (b.n < 84 + x) return true;
    t.id = rd32(b.p + (b.p[0] == 1 ? 20 : 12));
    t.altGroup = (uint16_t)rd16(b.p + 34 + x);
    memcpy(t.matrix, b.p + 40 + x, 36);
    t.w1616 = rd32(b.p + 76 + x); t.h1616 = rd32(b.p + 80 + x);
    if (!findBox(mdia.p, mdia.n, "mdhd", b) || b.n < 24) return true;
    t.ts = rd32(b.p + (b.p[0] == 1 ? 20 : 12)); if (!t.ts) t.ts = 1000;
    t.lang = (uint16_t)rd16(b.p + (b.p[0] == 1 ? 32 : 20));
    if (!findBox(stbl.p, stbl.n, "stsd", b)) return true;
    t.stsd.assign(b.start, b.start + b.full);
    parseStsd(t);

    // edit list: a leading gap, then where in the media the first shown moment is
    int64_t gap = 0, mstart = 0, mend = INT64_MAX, prev = 0; bool have = false; std::vector<std::pair<int64_t, int64_t>> parts;
    Box edts;
    if (findBox(trak.p, trak.n, "edts", edts) && findBox(edts.p, edts.n, "elst", b) && b.n >= 8) {
        bool v1 = b.p[0] == 1; uint32_t n = rd32(b.p + 4); const uint8_t* q = b.p + 8; size_t es = v1 ? 20 : 12;
        for (uint32_t i = 0; i < n && (size_t)(q - b.p) + es <= b.n; i++, q += es) {
            int64_t d = v1 ? (int64_t)rd64(q) : rd32(q), mt = v1 ? (int64_t)rd64(q + 8) : (int32_t)rd32(q + 4);
            double len = (double)d * t.ts / movieTs;
            if (mt < 0) { if (!have) gap += (int64_t)llround(len); continue; }
            int64_t stop = d ? mt + (int64_t)llround(len) : INT64_MAX;
            mstart = have ? std::min(mstart, mt) : mt; prev = have ? std::max(prev, stop) : stop; have = true; mend = prev;
            // pieces that simply follow each other are one piece
            if (!parts.empty() && llabs(parts.back().second - mt) <= t.ts / 500) parts.back().second = stop; else parts.push_back({ mt, stop });
        }
    }
    if (parts.size() > 1) for (auto& q : parts) t.parts.push_back({ q.first - (mstart - gap), q.second == INT64_MAX ? q.second : q.second - (mstart - gap) });
    int64_t zero = mstart - gap;

    Box stts, ctts, stsc, stsz, stco, stss;
    bool hC = findBox(stbl.p, stbl.n, "ctts", ctts) && ctts.n >= 8, hS = findBox(stbl.p, stbl.n, "stss", stss) && stss.n >= 8;
    bool c64 = false;
    if (findBox(stbl.p, stbl.n, "stts", stts) && findBox(stbl.p, stbl.n, "stsc", stsc) && findBox(stbl.p, stbl.n, "stsz", stsz) &&
        (findBox(stbl.p, stbl.n, "stco", stco) || (c64 = findBox(stbl.p, stbl.n, "co64", stco))) && stts.n >= 8 && stsc.n >= 8 && stsz.n >= 12 && stco.n >= 8) {
        uint32_t uni = rd32(stsz.p + 4), cnt = rd32(stsz.p + 8), nStts = std::min<uint32_t>(rd32(stts.p + 4), (uint32_t)((stts.n - 8) / 8));
        uint32_t nStsc = std::min<uint32_t>(rd32(stsc.p + 4), (uint32_t)((stsc.n - 8) / 12)), nCo = std::min<uint32_t>(rd32(stco.p + 4), (uint32_t)((stco.n - 8) / (c64 ? 8 : 4)));
        uint32_t nCt = hC ? std::min<uint32_t>(rd32(ctts.p + 4), (uint32_t)((ctts.n - 8) / 8)) : 0, nSs = hS ? std::min<uint32_t>(rd32(stss.p + 4), (uint32_t)((stss.n - 8) / 4)) : 0;
        if (!uni) cnt = std::min<uint32_t>(cnt, (uint32_t)((stsz.n - 12) / 4));
        bool raw = t.type == 'a' && uni && nStts >= 1 && rd32(stts.p + 12) == 1;
        if (raw) { t.stszUnit = uni; if (!t.bpp || uni != 1) { t.bpp = uni; t.upp = 1; } if (t.upp > 1024) raw = false; }
        else { t.bpp = 0; t.upp = 1; }
        uint32_t iSt = 0, lSt = nStts ? rd32(stts.p + 8) : 0, iCt = 0, lCt = nCt ? rd32(ctts.p + 8) : 0, iSs = 0, iSc = 0, done = 0;
        int64_t dts = 0;
        t.s.reserve(raw ? cnt / 1024 + nCo : cnt);
        for (uint32_t c = 0; c < nCo && done < cnt && nStsc; c++) {
            while (iSc + 1 < nStsc && rd32(stsc.p + 8 + (iSc + 1) * 12) <= c + 1) iSc++;
            uint32_t per = rd32(stsc.p + 12 + iSc * 12), desc = rd32(stsc.p + 16 + iSc * 12);
            int64_t off = c64 ? (int64_t)rd64(stco.p + 8 + (size_t)c * 8) : rd32(stco.p + 8 + (size_t)c * 4);
            per = std::min(per, cnt - done);
            if (raw) {
                while (per) {
                    uint32_t most = std::min(per, 1024u / t.upp * t.upp), u = 0, len = 0;
                    while (u < most) {      // a unit longer than one tick is followed by a gap: end the group there
                        while (!lSt && iSt + 1 < nStts) lSt = rd32(stts.p + 8 + ++iSt * 8);
                        uint32_t d = rd32(stts.p + 12 + iSt * 8), q = most - u; if (lSt) q = std::min(q, lSt); if (d > 1) q = 1;
                        u += q; len += q * std::max(1u, d); if (lSt) lSt -= q; if (d > 1 && u % t.upp == 0) break;
                    }
                    uint32_t bytes = (u + t.upp - 1) / t.upp * t.bpp;
                    t.s.push_back({ off, dts, dts, bytes, len, u, (uint16_t)desc, true });
                    off += bytes; dts += len; per -= u; done += u;
                }
                continue;
            }
            for (uint32_t i = 0; i < per; i++, done++) {
                while (!lSt && iSt + 1 < nStts) lSt = rd32(stts.p + 8 + ++iSt * 8);
                uint32_t d = nStts ? rd32(stts.p + 12 + iSt * 8) : 1; if (lSt) lSt--;
                int32_t co = 0;
                if (nCt) { while (!lCt && iCt + 1 < nCt) lCt = rd32(ctts.p + 8 + ++iCt * 8); if (lCt) { co = (int32_t)rd32(ctts.p + 12 + iCt * 8); lCt--; } }
                bool key = !hS;
                if (hS) { while (iSs < nSs && rd32(stss.p + 8 + iSs * 4) < done + 1) iSs++; key = iSs < nSs && rd32(stss.p + 8 + iSs * 4) == done + 1; }
                uint32_t sz = uni ? uni : rd32(stsz.p + 12 + (size_t)done * 4);
                t.s.push_back({ off, dts, dts + co, sz, d, 1, (uint16_t)desc, key });
                off += sz; dts += d;
            }
        }
    }
    for (auto& s : t.s) { s.dts -= zero; s.pts -= zero; }
    if (mend != INT64_MAX) t.endPts = mend - zero;
    m.tracks.push_back(std::move(t));
    zeros.push_back(zero);      // fragments need it: their times start from the media's own zero
    return true;
}

inline void parseMoof(Movie& m, const Bytes& moof, int64_t moofOff, const std::vector<Trex>& trex, const std::vector<int64_t>& zero, std::vector<int64_t>& next) {
    const uint8_t* p = moof.data(), * e = p + moof.size(); Box tr;
    while (nextBox(p, e, tr)) {
        if (tr.type != fcc("traf")) continue;
        Box b; if (!findBox(tr.p, tr.n, "tfhd", b) || b.n < 8) continue;
        uint32_t fl = rd32(b.p) & 0xffffff, id = rd32(b.p + 4); const uint8_t* q = b.p + 8, * be = b.p + b.n;
        int ti = -1; for (int i = 0; i < (int)m.tracks.size(); i++) if (m.tracks[i].id == id) ti = i;
        if (ti < 0) continue;
        Trex d = { id, 1, 0, 0, 0 }; for (auto& t : trex) if (t.id == id) d = t;
        int64_t base = moofOff;
        auto u32 = [&]() -> uint32_t { if (be - q < 4) return 0; uint32_t v = rd32(q); q += 4; return v; };
        if (fl & 1) { uint64_t hi = u32(); base = (int64_t)(hi << 32 | u32()); }
        if (fl & 2) d.desc = u32();
        if (fl & 8) d.dur = u32();
        if (fl & 0x10) d.size = u32();
        if (fl & 0x20) d.flags = u32();
        if (findBox(tr.p, tr.n, "tfdt", b) && b.n >= 8) next[ti] = (b.p[0] == 1 && b.n >= 12) ? (int64_t)rd64(b.p + 4) : rd32(b.p + 4);
        int64_t off = base;
        const uint8_t* r = tr.p, * re = tr.p + tr.n;
        while (nextBox(r, re, b)) {
            if (b.type != fcc("trun") || b.n < 8) continue;
            uint32_t f = rd32(b.p) & 0xffffff, n = rd32(b.p + 4); q = b.p + 8; be = b.p + b.n;
            if (f & 1) off = base + (int32_t)u32();
            uint32_t first = d.flags; bool hasFirst = (f & 4) != 0; if (hasFirst) first = u32();
            size_t each = 4 * (!!(f & 0x100) + !!(f & 0x200) + !!(f & 0x400) + !!(f & 0x800));
            if (each && n > (size_t)(be - q) / each) n = (uint32_t)((be - q) / each);
            if (!each && n > 10000000) continue;
            Track& t = m.tracks[ti];
            for (uint32_t i = 0; i < n; i++) {
                uint32_t dur = f & 0x100 ? u32() : d.dur, sz = f & 0x200 ? u32() : d.size;
                uint32_t sf = f & 0x400 ? u32() : (!i && hasFirst ? first : d.flags);
                int32_t co = f & 0x800 ? (int32_t)u32() : 0;
                uint32_t units = t.bpp && t.upp == 1 ? std::max(1u, sz / t.bpp) : 1;
                t.s.push_back({ off, next[ti] - zero[ti], next[ti] + co - zero[ti], sz, dur, units, (uint16_t)d.desc, t.type == 'a' || !(sf & 0x10000) });
                off += sz; next[ti] += dur;
            }
        }
    }
}

inline bool readMp4(Movie& m) {
    int64_t at = 0; Bytes moov; std::vector<Trex> trex; std::vector<int64_t> next, zero;
    struct Moof { int64_t body, start; size_t n; }; std::vector<Moof> moofs;
    while (at + 8 <= m.f.size) {
        uint8_t h[16]; if (!m.f.read(at, h, 8)) break;
        uint64_t sz = rd32(h); int hd = 8; uint32_t ty = rd32(h + 4);
        if (sz == 1) { if (!m.f.read(at, h, 16)) break; sz = rd64(h + 8); hd = 16; }
        if (sz == 0) sz = m.f.size - at;
        if (sz < (uint64_t)hd) break;
        bool whole = sz <= (uint64_t)(m.f.size - at);
        if (whole && sz < (1u << 30)) {
            size_t n = (size_t)sz - hd;
            if (ty == fcc("moov")) { moov.resize(n); if (!m.f.read(at + hd, moov.data(), n)) moov.clear(); }
            if (ty == fcc("ftyp")) { m.ftyp.resize((size_t)sz); m.f.read(at, m.ftyp.data(), m.ftyp.size()); }
            if (ty == fcc("moof")) moofs.push_back({ at + hd, at, n });
        }
        if (!whole) break;
        at += sz;
    }
    if (moov.empty()) { m.err = L"This file has no index (moov). The recording was probably cut off."; return false; }
    Box b; uint32_t mts = 1000;
    if (findBox(moov.data(), moov.size(), "cmov", b)) { m.err = L"Compressed QuickTime headers are not supported."; return false; }
    if (findBox(moov.data(), moov.size(), "mvhd", b) && b.n >= 28) {
        bool v1 = b.p[0] == 1; mts = rd32(b.p + (v1 ? 20 : 12)); if (!mts) mts = 1000;
        m.created = v1 ? rd64(b.p + 4) : rd32(b.p + 4);
    }
    const uint8_t* p = moov.data(), * e = p + moov.size();
    while (nextBox(p, e, b)) {
        if (b.type == fcc("trak")) parseTrak(m, b, mts, zero);
        if (b.type == fcc("mvex")) {
            const uint8_t* q = b.p, * qe = b.p + b.n; Box x;
            while (nextBox(q, qe, x)) if (x.type == fcc("trex") && x.n >= 24) trex.push_back({ rd32(x.p + 4), rd32(x.p + 8), rd32(x.p + 12), rd32(x.p + 16), rd32(x.p + 20) });
        }
    }
    if (!trex.empty()) {
        for (size_t i = 0; i < m.tracks.size(); i++) {
            auto& t = m.tracks[i];
            next.push_back(t.s.empty() ? 0 : t.s.back().dts + t.s.back().dur + zero[i]);
        }
        for (auto& mf : moofs) { Bytes d(mf.n); if (m.f.read(mf.body, d.data(), mf.n)) parseMoof(m, d, mf.start, trex, zero, next); }
        // the edit of a fragmented file often only covers the part known when it was written
        if (!moofs.empty()) for (auto& t : m.tracks) t.endPts = INT64_MAX;
    }
    return true;
}

// ---------------------------------------------------------------- box writer

struct Out {
    Bytes b;
    void u8(uint32_t v) { b.push_back((uint8_t)v); }
    void u16(uint32_t v) { u8(v >> 8); u8(v); }
    void u32(uint32_t v) { u16(v >> 16); u16(v); }
    void u64(uint64_t v) { u32((uint32_t)(v >> 32)); u32((uint32_t)v); }
    void put(const Bytes& d) { b.insert(b.end(), d.begin(), d.end()); }
    void put(const void* p, size_t n) { b.insert(b.end(), (const uint8_t*)p, (const uint8_t*)p + n); }
    void zero(int n) { b.insert(b.end(), n, 0); }
    size_t open(const char* t) { size_t at = b.size(); u32(0); put(t, 4); return at; }
    size_t openFull(const char* t, uint32_t vf) { size_t at = open(t); u32(vf); return at; }
    void close(size_t at) { set32(at, (uint32_t)(b.size() - at)); }
    void set32(size_t at, uint32_t v) { b[at] = v >> 24; b[at + 1] = v >> 16; b[at + 2] = v >> 8; b[at + 3] = v; }
};

// ---------------------------------------------------------------- mkv / webm in

struct MkvReader {
    const InFile& f; int64_t at = 0, bufAt = -1; Bytes buf; size_t have = 0;
    MkvReader(const InFile& f) : f(f), buf(16384) {}
    bool peek(void* d, size_t n) {
        if (bufAt < 0 || at < bufAt || at + (int64_t)n > bufAt + (int64_t)have) {
            if (at >= f.size) return false;
            have = (size_t)std::min<int64_t>(buf.size(), f.size - at); bufAt = at;
            if (!f.read(at, buf.data(), have)) { have = 0; return false; }
            if (have < n) return false;
        }
        memcpy(d, buf.data() + (at - bufAt), n); return true;
    }
    bool get(void* d, size_t n) { if (!peek(d, n)) return false; at += n; return true; }
    bool id(uint32_t& v) {
        uint8_t c; if (!peek(&c, 1)) return false;
        int n = c & 0x80 ? 1 : c & 0x40 ? 2 : c & 0x20 ? 3 : c & 0x10 ? 4 : 0; if (!n) return false;
        uint8_t d[4]; if (!get(d, n)) return false;
        v = 0; for (int i = 0; i < n; i++) v = v << 8 | d[i];
        return true;
    }
    // returns the length of the number in bytes, 0 on failure; unknown sizes come back as -1
    int num(int64_t& v) {
        uint8_t c; if (!peek(&c, 1) || !c) return 0;
        int n = 1; while (!(c & (0x80 >> (n - 1)))) n++;
        uint8_t d[8]; if (!get(d, n)) return 0;
        uint64_t x = d[0] & (0xff >> n); bool ones = x == (uint64_t)(0xff >> n);
        for (int i = 1; i < n; i++) { x = x << 8 | d[i]; ones = ones && d[i] == 0xff; }
        v = ones ? -1 : (int64_t)x; return n;
    }
};

struct MkvTrack {
    uint64_t num = 0, type = 0, defDur = 0, delay = 0, w = 0, h = 0, dw = 0, dh = 0, ch = 1, bits = 0, unit = 0;
    double rate = 8000; std::string codec, lang = "eng"; Bytes priv; bool encoded = false;
    int cp = 2, ct = 2, cm = 2, full = 0; bool colour = false;
    struct Blk { int64_t off; uint32_t size; int64_t ns; uint32_t dur; bool key; bool first; };
    std::vector<Blk> b;
};

inline void mkvTrackParse(MkvTrack& t, const uint8_t* p, const uint8_t* e) {
    while (p < e) {
        int n = *p & 0x80 ? 1 : *p & 0x40 ? 2 : *p & 0x20 ? 3 : *p & 0x10 ? 4 : 0; if (!n || e - p < n + 1) return;
        uint32_t id = 0; while (n--) id = id << 8 | *p++;
        if (!*p) return;
        n = 1; while (!(*p & (0x80 >> (n - 1)))) n++;
        if (e - p < n) return;
        uint64_t sz = *p++ & (0xff >> n); while (--n) sz = sz << 8 | *p++;
        if (sz > (uint64_t)(e - p)) return;
        uint64_t u = 0; if (sz <= 8) for (uint64_t i = 0; i < sz; i++) u = u << 8 | p[i];
        std::string s((const char*)p, (size_t)sz); while (!s.empty() && !s.back()) s.pop_back();
        switch (id) {
        case 0xD7: t.num = u; break;
        case 0x83: t.type = u; break;
        case 0x86: t.codec = s; break;
        case 0x63A2: t.priv.assign(p, p + sz); break;
        case 0x23E383: t.defDur = u; break;
        case 0x56AA: t.delay = u; break;
        case 0x22B59C: t.lang = s; break;
        case 0x54B2: t.unit = u; break;
        case 0x6D80: t.encoded = true; break;
        case 0xB0: t.w = u; break;
        case 0xBA: t.h = u; break;
        case 0x54B0: t.dw = u; break;
        case 0x54BA: t.dh = u; break;
        case 0x55B1: t.cm = (int)u; t.colour = true; break;
        case 0x55BA: t.ct = (int)u; t.colour = true; break;
        case 0x55BB: t.cp = (int)u; t.colour = true; break;
        case 0x55B9: t.full = u == 2; t.colour = true; break;
        case 0x9F: t.ch = u; break;
        case 0x6264: t.bits = u; break;
        case 0xB5:
            if (sz == 4) { uint32_t x = (uint32_t)u; float f; memcpy(&f, &x, 4); t.rate = f; }
            if (sz == 8) { double d; memcpy(&d, &u, 8); t.rate = d; }
            break;
        case 0xE0: case 0xE1: case 0x55B0: mkvTrackParse(t, p, p + sz); break;
        }
        p += sz;
    }
}

inline void writeEsds(Out& o, int oti, const Bytes& asc) {
    size_t at = o.openFull("esds", 0);
    int n5 = asc.empty() ? 0 : 5 + (int)asc.size();
    auto len = [&](int n) { o.u8(0x80); o.u8(0x80); o.u8(0x80 | n >> 7); o.u8(n & 127); };
    o.u8(3); len(3 + 5 + 13 + n5 + 6); o.u16(0); o.u8(0);
    o.u8(4); len(13 + n5); o.u8(oti); o.u8(0x15); o.zero(3); o.u32(0); o.u32(0);
    if (n5) { o.u8(5); len((int)asc.size()); o.put(asc); }
    o.u8(6); len(1); o.u8(2);
    o.close(at);
}

inline uint32_t opusDur(const uint8_t* p, size_t n) {
    if (!n) return 960;
    int c = p[0] >> 3; static const int a[4] = { 480, 960, 1920, 2880 }, b[4] = { 120, 240, 480, 960 };
    int d = c < 12 ? a[c & 3] : c < 16 ? a[c & 1] : b[c & 3];
    int k = p[0] & 3; k = k == 0 ? 1 : k < 3 ? 2 : n > 1 ? p[1] & 63 : 1;
    return d * k;
}

inline bool mkvToTrack(Movie& m, MkvTrack& k) {
    std::wstring name(k.codec.begin(), k.codec.end());
    if (k.b.empty()) return true;
    if (k.encoded) { m.err = L"This mkv has compressed or encrypted tracks, which are not supported."; return false; }
    Track t; t.type = k.type == 1 ? 'v' : 'a'; t.id = (uint32_t)k.num;
    if (k.lang.size() == 3) t.lang = (uint16_t)(((k.lang[0] - 0x60) & 31) << 10 | ((k.lang[1] - 0x60) & 31) << 5 | ((k.lang[2] - 0x60) & 31));
    { Out o; int one = 0x10000, w = 0x40000000; o.u32(one); o.zero(12); o.u32(one); o.zero(12); o.u32(w); memcpy(t.matrix, o.b.data(), 36); }
    { Out o; size_t at = o.openFull("hdlr", 0); o.u32(0); o.put(t.type == 'v' ? "vide" : "soun", 4); o.zero(12); o.u8(0); o.close(at); t.hdlr = o.b; }
    uint8_t head[16] = {}; m.f.read(k.b[0].off, head, std::min<size_t>(16, k.b[0].size));
    Out o; size_t sd = o.openFull("stsd", 0); o.u32(1);
    const std::string& c = k.codec; int pkt = 0;
    if (t.type == 'v') {
        const char* cc = c == "V_MPEG4/ISO/AVC" ? "avc1" : c == "V_MPEGH/ISO/HEVC" ? "hvc1" : c == "V_AV1" ? "av01" : c == "V_VP9" ? "vp09" : 0;
        if (!cc || (k.priv.empty() && c != "V_VP9")) { m.err = L"This video codec can't be cut here: " + name; return false; }
        size_t en = o.open(cc); o.zero(6); o.u16(1); o.zero(16); o.u16((uint32_t)k.w); o.u16((uint32_t)k.h); o.u32(0x480000); o.u32(0x480000); o.u32(0); o.u16(1); o.zero(32); o.u16(24); o.u16(0xffff);
        size_t x = o.open(c == "V_VP9" ? "vpcC" : cc[0] == 'a' && cc[2] == 'c' ? "avcC" : cc[0] == 'h' ? "hvcC" : "av1C");
        if (c == "V_VP9") {
            int prof = (head[0] >> 5 & 1) | (head[0] >> 4 & 1) << 1, depth = 8;
            if (prof >= 2) depth = (prof == 3 ? head[4] >> 6 & 1 : head[4] >> 7) ? 12 : 10;
            o.u32(0x01000000); o.u8(prof); o.u8(k.h > 1100 ? 51 : 41); o.u8(depth << 4 | (prof & 1 ? 3 : 1) << 1 | k.full); o.u8(k.cp); o.u8(k.ct); o.u8(k.cm); o.u16(0);
        } else o.put(k.priv);
        o.close(x);
        if (k.colour) { x = o.open("colr"); o.put("nclx", 4); o.u16(k.cp); o.u16(k.ct); o.u16(k.cm); o.u8(k.full << 7); o.close(x); }
        if (k.unit > 2 || !k.dw || !k.dh) { k.dw = k.w; k.dh = k.h; }
        double aspect = (double)k.dw * k.h / ((double)k.dh * k.w);
        t.h1616 = (uint32_t)k.h << 16; t.w1616 = (uint32_t)llround(k.w * aspect * 65536);
        if (fabs(aspect - 1) > 1e-3) { x = o.open("pasp"); o.u32((uint32_t)(k.dw * k.h)); o.u32((uint32_t)(k.dh * k.w)); o.close(x); }
        o.close(en);
    } else {
        int rate = (int)llround(k.rate), bits = (int)k.bits; bool pcm = false;
        const char* cc = 0;
        if (c.compare(0, 5, "A_AAC") == 0 && !k.priv.empty()) { cc = "mp4a"; pkt = 1024; }
        else if (c == "A_OPUS" && k.priv.size() >= 19) { cc = "Opus"; rate = 48000; }
        else if (c == "A_MPEG/L3") { cc = "mp4a"; pkt = rate >= 32000 ? 1152 : 576; }
        else if (c == "A_FLAC" && k.priv.size() > 4) cc = "fLaC";
        else if (c == "A_AC3") { cc = "ac-3"; pkt = 1536; }
        else if (c == "A_PCM/INT/LIT" || c == "A_PCM/INT/BIG") { cc = "ipcm"; pcm = true; }
        else if (c == "A_PCM/FLOAT/IEEE") { cc = "fpcm"; pcm = true; }
        if (!cc) { m.err = L"This audio codec can't be cut here: " + name; return false; }
        t.ts = rate;
        size_t en = o.open(cc); o.zero(6); o.u16(1); o.zero(8); o.u16((uint32_t)k.ch); o.u16(pcm ? bits : 16); o.u32(0); o.u32(rate < 65536 ? (uint32_t)rate << 16 : 0);
        if (cc[0] == 'm') writeEsds(o, pkt == 1024 ? 0x40 : rate >= 32000 ? 0x6B : 0x69, pkt == 1024 ? k.priv : Bytes());
        if (cc[0] == 'O') {
            const uint8_t* q = k.priv.data(); size_t x = o.open("dOps");
            o.u8(0); o.u8(q[9]); o.u8(q[11]); o.u8(q[10]); o.u8(q[15]); o.u8(q[14]); o.u8(q[13]); o.u8(q[12]); o.u8(q[17]); o.u8(q[16]); o.put(q + 18, k.priv.size() - 18); o.close(x);
        }
        if (!strcmp(cc, "fLaC")) { size_t x = o.openFull("dfLa", 0); o.put(k.priv.data() + 4, k.priv.size() - 4); o.close(x); }
        if (!strcmp(cc, "ac-3")) {
            int fs = head[4] >> 6, fr = head[4] & 63, bsid = head[5] >> 3, mod = head[5] & 7, ac = head[6] >> 5, bit = 3;
            if ((ac & 1) && ac != 1) bit += 2; if (ac & 4) bit += 2; if (ac == 2) bit += 2;
            int lfe = (head[6] << 8 | head[7]) >> (15 - bit) & 1;
            uint32_t v = fs << 22 | bsid << 17 | mod << 14 | ac << 11 | lfe << 10 | (fr >> 1) << 5;
            size_t x = o.open("dac3"); o.u8(v >> 16); o.u8(v >> 8); o.u8(v); o.close(x);
        }
        if (pcm) {
            size_t x = o.openFull("pcmC", 0); o.u8(c == "A_PCM/INT/BIG" ? 0 : 1); o.u8(bits); o.close(x);
            t.bpp = t.stszUnit = (uint32_t)(k.ch * bits / 8); if (!t.bpp) { m.err = L"Broken PCM track."; return false; }
        }
        o.close(en);
    }
    o.close(sd); t.stsd = o.b;
    uint32_t upp = t.upp, bpp = t.bpp; parseStsd(t); t.upp = upp; t.bpp = bpp;

    if (t.type == 'v') {
        // mkv times are rounded to milliseconds; if they sit on a regular frame rate, put them back on it exactly
        uint32_t num = 0, den = 1; int64_t t0 = INT64_MAX; for (auto& b : k.b) t0 = std::min(t0, b.ns);
        if (k.defDur) {
            double fps = 1e9 / k.defDur, r = floor(fps + 0.5);
            if (fabs(fps - r) < 1e-3 * fps / 10 && r >= 1) { num = (uint32_t)r; }
            else if (r >= 1 && fabs(fps * 1.001 - r) < 1e-3 * fps / 10) { num = (uint32_t)r * 1000; den = 1001; }
            for (auto& b : k.b) if (num) { double x = (b.ns - t0) * 1e-9 * num / den; if (fabs(x - floor(x + .5)) * den / num > 0.0012) num = 0; }
        }
        if (num) { int mul = 1; if (den == 1) while (num * mul < 10000) mul *= 2; t.ts = num * mul; den *= mul; }
        else t.ts = 90000;
        for (auto& b : k.b) {
            int64_t p = num ? (int64_t)floor((b.ns - t0) * 1e-9 * t.ts / den + .5) * den + (int64_t)llround(t0 * 1e-9 * t.ts) : (int64_t)llround(b.ns * 1e-9 * t.ts);
            t.s.push_back({ b.off, 0, p, b.size, num ? den : k.defDur ? (uint32_t)llround(k.defDur * 1e-9 * t.ts) : t.ts / 30, 1, 1, b.key });
        }
        // decode times: the shown times in rising order
        std::vector<int64_t> d; for (auto& s : t.s) d.push_back(s.pts);
        std::sort(d.begin(), d.end());
        for (size_t i = 0; i < d.size(); i++) t.s[i].dts = d[i];
    } else {
        int64_t want = 0; bool any = false; bool opus = k.codec == "A_OPUS";
        for (size_t i = 0; i < k.b.size(); i++) {
            auto& b = k.b[i]; uint32_t units = 1, dur = pkt;
            if (t.bpp) dur = units = b.size / t.bpp;
            else if (opus) { uint8_t h[2] = {}; m.f.read(b.off, h, std::min<uint32_t>(2, b.size)); dur = opusDur(h, b.size); }
            else if (!pkt) {
                if (k.defDur) dur = (uint32_t)llround(k.defDur * 1e-9 * t.ts);
                else if (i + 1 < k.b.size()) dur = (uint32_t)std::max<int64_t>(1, llround((k.b[i + 1].ns - b.ns) * 1e-9 * t.ts));
                else dur = t.s.empty() ? 1024 : t.s.back().dur;
            }
            if (!units) continue;
            int64_t p = llround((b.ns - (double)k.delay) * 1e-9 * t.ts);
            if (any && (!b.first || llabs(p - want) < t.ts / 200)) p = want;
            t.s.push_back({ b.off, p, p, b.size, dur, units, 1, true });
            want = p + dur; any = true;
        }
    }
    m.tracks.push_back(std::move(t));
    return true;
}

inline bool readMkv(Movie& m) {
    m.mkv = true;
    MkvReader r(m.f); std::vector<MkvTrack> ts; uint64_t scale = 1000000; int64_t cluster = 0;
    MkvTrack* last = 0; size_t lastN = 0;
    uint32_t id; int64_t sz;
    // Segment, Info, Cluster and BlockGroup are simply walked into, so files with unknown sizes work too
    while (r.id(id)) {
        if (!r.num(sz)) break;
        if (id == 0x18538067 || id == 0x1549A966 || id == 0x1F43B675 || id == 0xA0) continue;
        if (sz < 0) break;
        int64_t end = r.at + sz;
        if (end > m.f.size) break;
        auto uval = [&]() { uint8_t d[8]; uint64_t v = 0; if (sz <= 8 && r.get(d, (size_t)sz)) for (int i = 0; i < sz; i++) v = v << 8 | d[i]; return v; };
        if (id == 0x2AD7B1) { scale = uval(); if (!scale) scale = 1000000; }
        else if (id == 0xE7) cluster = (int64_t)uval();
        else if (id == 0x9B && last) { uint32_t d = (uint32_t)uval(); for (size_t i = last->b.size() - lastN; i < last->b.size(); i++) last->b[i].dur = d; }
        else if (id == 0xFB && last) for (size_t i = last->b.size() - lastN; i < last->b.size(); i++) last->b[i].key = false;
        else if (id == 0x1654AE6B && sz < (64 << 20) && ts.empty()) {
            Bytes d((size_t)sz); if (!m.f.read(r.at, d.data(), d.size())) break;
            const uint8_t* p = d.data(), * e = p + d.size();
            while (e - p > 2) {
                bool entry = *p == 0xAE; int n = *p & 0x80 ? 1 : *p & 0x40 ? 2 : *p & 0x20 ? 3 : 4; p += n;
                if (p >= e || !*p) break;
                n = 1; while (!(*p & (0x80 >> (n - 1)))) n++;
                if (e - p < n) break;
                uint64_t s = *p++ & (0xff >> n); while (--n) s = s << 8 | *p++;
                if (s > (uint64_t)(e - p)) break;
                if (entry) { ts.emplace_back(); mkvTrackParse(ts.back(), p, p + s); }
                p += s;
            }
        }
        else if (id == 0xA3 || id == 0xA1) {
            int64_t num; uint8_t h[3]; last = 0;
            if (r.num(num) && r.get(h, 3)) {
                for (auto& t : ts) if ((int64_t)t.num == num && (t.type == 1 || t.type == 2)) last = &t;
                if (last) {
                    int64_t ns = (cluster + (int16_t)(h[0] << 8 | h[1])) * (int64_t)scale; bool key = id == 0xA1 || (h[2] & 0x80);
                    int lace = h[2] >> 1 & 3; std::vector<int64_t> sizes; bool ok = true;
                    if (lace) {
                        uint8_t n; ok = r.get(&n, 1); int cnt = n + 1; int64_t sum = 0;
                        if (lace == 1) for (int i = 0; ok && i < cnt - 1; i++) { int64_t s = 0; uint8_t c; do { ok = r.get(&c, 1); s += c; } while (ok && c == 255); sizes.push_back(s); sum += s; }
                        if (lace == 3) for (int i = 0; ok && i < cnt - 1; i++) {
                            int64_t s; int l = r.num(s); ok = l > 0;
                            if (i) s = sizes.back() + s - (((int64_t)1 << (7 * l - 1)) - 1);
                            sizes.push_back(s); sum += s; if (s < 0) ok = false;
                        }
                        if (lace == 2) for (int i = 0; i < cnt - 1; i++) { sizes.push_back((end - r.at) / cnt); sum += sizes.back(); }
                        sizes.push_back(end - r.at - sum); if (sizes.back() < 0) ok = false;
                    } else sizes.push_back(end - r.at);
                    lastN = 0; int64_t off = r.at;
                    if (ok) for (int64_t s : sizes) { last->b.push_back({ off, (uint32_t)s, ns, 0, key, !lastN }); off += s; lastN++; }
                }
            }
        }
        r.at = end;
    }
    for (auto& t : ts) if (t.type == 1 || t.type == 2) if (!mkvToTrack(m, t)) return false;
    { Out o; size_t at = o.open("ftyp"); o.put("isom", 4); o.u32(512); o.put("isomiso2mp41", 12); o.close(at); m.ftyp = o.b; }
    return true;
}

// ---------------------------------------------------------------- open

inline bool openMovie(Movie& m, const std::wstring& path) {
    m.path = path;
    if (!m.f.open(path)) { m.err = L"Can't open the file."; return false; }
    uint8_t h[12] = {}; m.f.read(0, h, (size_t)std::min<int64_t>(12, m.f.size));
    uint32_t t = rd32(h + 4); bool ok;
    if (rd32(h) == 0x1A45DFA3) ok = readMkv(m);
    else if (t == fcc("ftyp") || t == fcc("moov") || t == fcc("mdat") || t == fcc("wide") || t == fcc("free") || t == fcc("skip")) ok = readMp4(m);
    else { m.err = L"Not a mp4, mov, m4v, mkv or webm file."; return false; }
    if (!ok) return false;
    // one picture track: the one with the most frames (others are cover art). All sound tracks stay.
    size_t best = 0;
    for (size_t i = 0; i < m.tracks.size(); i++) if (m.tracks[i].type == 'v' && m.tracks[i].s.size() > best) { best = m.tracks[i].s.size(); m.v = (int)i; }
    if (m.v < 0) { m.err = L"There is no video in this file."; return false; }
    for (size_t i = 0; i < m.tracks.size(); i++) {
        Track& a = m.tracks[i];
        if (a.type == 'a' && !a.s.empty() && (m.a < 0 || (!(m.tracks[m.a].tkFlags & 1) && (a.tkFlags & 1)))) m.a = (int)i;
        for (auto& s : a.s) if (s.off < 0 || s.off + s.size > m.f.size) { m.err = L"The file is cut off: part of its data is missing."; return false; }
    }
    Track& v = m.tracks[m.v];
    v.ord.resize(v.s.size()); for (uint32_t i = 0; i < v.ord.size(); i++) v.ord[i] = i;
    std::stable_sort(v.ord.begin(), v.ord.end(), [&](uint32_t a, uint32_t b) { return v.s[a].pts < v.s[b].pts; });
    int n = (int)v.ord.size(), a = 0, z = n;
    auto endOf = [&](int i) { return i + 1 < n ? v.s[v.ord[i + 1]].pts : v.s[v.ord[i]].pts + std::max<uint32_t>(1, v.s[v.ord[i]].dur); };
    auto tol = [&](int i) { return std::min<int64_t>(v.ts / 500 + 1, (endOf(i) - v.s[v.ord[i]].pts) / 2); };
    while (a < n - 1 && endOf(a) <= tol(a)) a++;
    if (v.endPts != INT64_MAX) while (z > a + 1 && v.s[v.ord[z - 1]].pts >= v.endPts - tol(z - 1)) z--;
    v.vis0 = a; v.visN = z - a;
    for (auto& q : v.parts) {
        int s = -1, e = -1;
        for (int i = a; i < z; i++) { int64_t p = v.s[v.ord[i]].pts, t = tol(i); if (p >= q.first - t && p < q.second - t) { if (s < 0) s = i - a; e = i - a; } }
        if (s >= 0) { m.parts.push_back({ s, e }); m.partEnd.push_back(std::max(q.second, v.s[v.ord[a + e]].pts + 1)); }
    }
    return true;
}

// ---------------------------------------------------------------- cut

struct ClipRef { const Movie* m; int S, E; };

struct CutSample : Sample { int src = 0; bool head = false; };      // which clip it comes from; head: that clip's decoder headers go in front

struct CutTrack {
    const Track* t; uint32_t ts = 1; std::vector<CutSample> s;
    struct Edit { int64_t len, at; }; std::vector<Edit> edits;      // len in movie ticks, at in track ticks (-1 = nothing)
    int64_t shift = 0;
    int64_t len() const { int64_t n = 0; for (auto& e : edits) n += e.len; return n; }
    struct Chunk { size_t first, n; int64_t off; }; std::vector<Chunk> chunks;
};

// SPS and PPS out of an avcC, each with its length in front, as they appear inside samples
inline Bytes avcHeaders(const Bytes& e) {
    Bytes o; if (e.size() < 7) return o;
    int nal = (e[4] & 3) + 1; size_t p = 5;
    for (int k = 0; k < 2 && p < e.size(); k++) {
        int n = e[p++] & (k ? 255 : 31);
        while (n-- && p + 2 <= e.size()) { size_t l = rd16(&e[p]); p += 2; if (p + l > e.size()) return o; for (int i = nal - 1; i >= 0; i--) o.push_back((uint8_t)(l >> (8 * i))); o.insert(o.end(), e.begin() + p, e.begin() + p + l); p += l; }
    }
    return o;
}

// sound tracks that have anything in them
inline std::vector<const Track*> soundOf(const Movie& m) { std::vector<const Track*> r; for (auto& t : m.tracks) if (t.type == 'a' && !t.s.empty()) r.push_back(&t); return r; }

// decode index of the key frame needed to show presentation index p (over all samples)
inline int keyFor(const Track& t, int p) {
    int k = (int)t.ord[p]; int64_t pts = t.s[k].pts;
    while (k > 0 && !(t.s[k].key && t.s[k].pts <= pts)) k--;
    return k;
}

// H.264 and HEVC also have key frames that do not reset the decoder. After another clip those come out in the wrong order.
inline bool cleanStart(const ClipRef& c) {
    const Track& t = c.m->vt(); bool avc = t.codec == fcc("avc1") || t.codec == fcc("avc3"), hevc = t.codec == fcc("hvc1") || t.codec == fcc("hev1") || t.codec == fcc("dvh1") || t.codec == fcc("dvhe");
    if (!avc && !hevc) return true; if (t.extra.size() < (avc ? 7u : 23u)) return false;
    const Sample& s = t.s[keyFor(t, t.vis0 + c.S)]; size_t nal = (t.extra[avc ? 4 : 21] & 3) + 1, p = 0; Bytes b(s.size); if (!s.size || !c.m->f.read(s.off, b.data(), b.size())) return false;
    while (p + nal < b.size()) { size_t l = 0; for (size_t k = 0; k < nal; k++) l = l << 8 | b[p + k]; p += nal; int ty = avc ? b[p] & 31 : b[p] >> 1 & 63; if (avc ? ty == 5 : ty >= 16 && ty <= 20) return true; if (l > b.size() - p) break; p += l; }
    return false;
}

// can these clips be put into one file without re-encoding? If not, why says what is different
inline bool canJoin(const std::vector<ClipRef>& c, std::wstring& why) {
    const Track& a = c[0].m->vt(); auto sa = soundOf(*c[0].m); bool avc = a.codec == fcc("avc1") || a.codec == fcc("avc3");
    for (size_t i = 1; i < c.size(); i++) {
        if (c[i].m == c[0].m) continue;
        const Track& b = c[i].m->vt(); auto sb = soundOf(*c[i].m);
        if (a.width != b.width || a.height != b.height || a.w1616 != b.w1616 || a.h1616 != b.h1616 || memcmp(a.matrix, b.matrix, 36)) { why = L"different picture sizes"; return false; }
        if (a.codec != b.codec) { why = L"different video codecs"; return false; }
        if (a.extra != b.extra && !(avc && a.extra.size() > 6 && b.extra.size() > 6 && a.extra[1] == b.extra[1] && a.extra[1] <= 100 && (a.extra[4] & 3) == (b.extra[4] & 3))) { why = L"different video settings"; return false; }
        if (a.extra.empty() && a.stsd != b.stsd) { why = L"different video settings"; return false; }
        if (sa.size() != sb.size()) { why = L"different sound tracks"; return false; }
        for (size_t k = 0; k < sa.size(); k++) { const Track& p = *sa[k], & q = *sb[k]; if (p.codec != q.codec || p.extra != q.extra || p.ts != q.ts || p.channels != q.channels || p.rate != q.rate || p.bits != q.bits || p.bpp != q.bpp || p.upp != q.upp || p.stszUnit != q.stszUnit || p.pcmFlags != q.pcmFlags) { why = L"different sound formats"; return false; } }
    }
    for (auto& r : c) for (auto& t : r.m->tracks) for (auto& s : t.s) if (s.desc != 1 && c.size() > 1) { why = L"a format change inside a clip"; return false; }
    for (size_t i = 1; i < c.size(); i++) if (!cleanStart(c[i])) { why = L"no clean key frame to join at"; return false; }
    return true;
}

inline uint32_t movieScale(uint32_t m) { while (m < 10000) m *= 2; return m; }

inline void writeMoov(Out& o, const Movie& m, std::vector<CutTrack>& ct, uint32_t mts, int64_t base, bool c64) {
    size_t moov = o.open("moov");
    int64_t total = 0; for (auto& c : ct) total = std::max(total, c.len());
    auto dur = [&](bool v1, int64_t d) { if (v1) o.u64(d); else o.u32((uint32_t)d); };
    bool big = total > 0xffffffffll || m.created > 0xffffffffull;
    size_t x = o.openFull("mvhd", big ? 0x01000000 : 0);
    dur(big, m.created); dur(big, m.created); o.u32(mts); dur(big, total);
    o.u32(0x10000); o.u16(0x100); o.zero(10); o.u32(0x10000); o.zero(12); o.u32(0x10000); o.zero(12); o.u32(0x40000000); o.zero(24); o.u32((uint32_t)ct.size() + 1); o.close(x);
    int id = 0;
    for (auto& c : ct) {
        const Track& t = *c.t; id++;
        size_t trak = o.open("trak");
        x = o.openFull("tkhd", (big ? 0x01000000 : 0) | (t.tkFlags & 0xffffff)); dur(big, m.created); dur(big, m.created); o.u32(id); o.u32(0); dur(big, c.len());
        o.zero(8); o.u16(0); o.u16(t.altGroup); o.u16(t.type == 'a' ? 0x100 : 0); o.u16(0); o.put(t.matrix, 36); o.u32(t.w1616); o.u32(t.h1616); o.close(x);
        size_t edts = o.open("edts"); bool e1 = total > 0xffffffffll; for (auto& e : c.edits) if (e.at > 0x7fffffffll) e1 = true;
        x = o.openFull("elst", e1 ? 0x01000000 : 0); o.u32((uint32_t)c.edits.size());
        for (auto& e : c.edits) { dur(e1, e.len); dur(e1, e.at); o.u32(0x10000); }
        o.close(x); o.close(edts);
        size_t mdia = o.open("mdia");
        int64_t media = 0; size_t n = c.s.size(); std::vector<uint32_t> dl(n);
        for (size_t i = 0; i < n; i++) { dl[i] = i + 1 < n ? (uint32_t)std::max<int64_t>(0, c.s[i + 1].dts - c.s[i].dts) : c.s[i].dur; media += dl[i]; }
        bool m1 = media > 0xffffffffll || big;
        x = o.openFull("mdhd", m1 ? 0x01000000 : 0); dur(m1, m.created); dur(m1, m.created); o.u32(c.ts); dur(m1, media); o.u16(t.lang); o.u16(0); o.close(x);
        o.put(t.hdlr);
        size_t minf = o.open("minf");
        if (t.type == 'v') { x = o.openFull("vmhd", 1); o.zero(8); o.close(x); } else { x = o.openFull("smhd", 0); o.zero(4); o.close(x); }
        size_t dinf = o.open("dinf"); x = o.openFull("dref", 0); o.u32(1); size_t y = o.openFull("url ", 1); o.close(y); o.close(x); o.close(dinf);
        size_t stbl = o.open("stbl");
        o.put(t.stsd);
        bool raw = t.bpp != 0;
        // runs of equal values, the way stts and ctts want them
        auto runs = [&](const char* name, auto val, auto count) {
            size_t b = o.openFull(name, 0), at = o.b.size(); o.u32(0); uint32_t k = 0;
            for (size_t i = 0; i < n;) { uint32_t v = val(i), q = 0; while (i < n && val(i) == v) q += count(i++); o.u32(q); o.u32(v); k++; }
            o.set32(at, k); o.close(b);
        };
        if (raw) {      // every unit lasts one tick, the last one before a gap also covers the gap
            size_t b = o.openFull("stts", 0), at = o.b.size(); o.u32(0); uint32_t k = 0, q = 0;
            for (size_t i = 0; i < n; i++) { q += c.s[i].units; if (i + 1 == n || dl[i] <= c.s[i].units) continue; if (q > 1) { o.u32(q - 1); o.u32(1); k++; } o.u32(1); o.u32(1 + dl[i] - c.s[i].units); k++; q = 0; }
            if (q) { o.u32(q); o.u32(1); k++; }
            o.set32(at, k); o.close(b);
        } else runs("stts", [&](size_t i) { return dl[i]; }, [](size_t) { return 1u; });
        bool co = false, allKey = true;
        for (auto& s : c.s) { if (s.pts - s.dts + c.shift) co = true; if (!s.key) allKey = false; }
        if (co && !raw) runs("ctts", [&](size_t i) { return (uint32_t)(c.s[i].pts - c.s[i].dts + c.shift); }, [](size_t) { return 1u; });
        if (!allKey) { x = o.openFull("stss", 0); size_t at = o.b.size(); o.u32(0); uint32_t k = 0; for (size_t i = 0; i < n; i++) if (c.s[i].key) { o.u32((uint32_t)i + 1); k++; } o.set32(at, k); o.close(x); }
        x = o.openFull("stsc", 0); size_t at = o.b.size(); o.u32(0); uint32_t k = 0, pn = 0, pd = 0;
        for (size_t i = 0; i < c.chunks.size(); i++) {
            uint32_t q = 0; for (size_t j = 0; j < c.chunks[i].n; j++) q += raw ? c.s[c.chunks[i].first + j].units : 1;
            uint32_t d = c.s[c.chunks[i].first].desc;
            if (q != pn || d != pd) { o.u32((uint32_t)i + 1); o.u32(q); o.u32(d); pn = q; pd = d; k++; }
        }
        o.set32(at, k); o.close(x);
        x = o.openFull("stsz", 0);
        if (raw) { uint32_t q = 0; for (auto& s : c.s) q += s.units; o.u32(t.stszUnit); o.u32(q); }
        else { o.u32(0); o.u32((uint32_t)n); for (auto& s : c.s) o.u32(s.size); }
        o.close(x);
        x = o.openFull(c64 ? "co64" : "stco", 0); o.u32((uint32_t)c.chunks.size());
        for (auto& h : c.chunks) if (c64) o.u64(base + h.off); else o.u32((uint32_t)(base + h.off));
        o.close(x);
        o.close(stbl); o.close(minf); o.close(mdia); o.close(trak);
    }
    o.close(moov);
}

// The clips one after the other, each from frame S to E, both included. Copying starts at the key frame the first frame
// depends on; an edit list makes players show exactly S to E of every clip. All tracks of a clip begin at the same place in
// the file's own time, so even a player that ignores the edit list keeps picture and sound together.
inline bool exportCut(const std::vector<ClipRef>& clips, const std::wstring& path, std::atomic<int>& permille, std::atomic<bool>& cancel, std::wstring& err) {
    const Movie& m = *clips[0].m; const Track& v0 = m.vt();
    uint64_t lcm = 1; for (auto& r : clips) { uint64_t a = lcm, b = r.m->vt().ts; while (b) { uint64_t q = a % b; a = b; b = q; } lcm = std::min<uint64_t>(lcm / a * r.m->vt().ts, 1ull << 40); }
    uint32_t vts = lcm <= 60000000 ? (uint32_t)lcm : 1000000, mts = movieScale(vts); int mul = mts / vts;
    std::vector<CutTrack> ct(1 + soundOf(m).size()); ct[0].t = &v0; ct[0].ts = vts;
    { auto s = soundOf(m); for (size_t i = 0; i < s.size(); i++) { ct[i + 1].t = s[i]; ct[i + 1].ts = s[i]->ts; } }
    std::vector<Bytes> heads(clips.size()); bool mixed = false;
    for (auto& r : clips) if (r.m->vt().extra != v0.extra) mixed = true;
    if (mixed) for (size_t i = 0; i < clips.size(); i++) heads[i] = avcHeaders(clips[i].m->vt().extra);
    std::vector<int64_t> soundEnd(ct.size()); int64_t place = 0;    // place: where the next clip goes, in vts ticks
    auto scale = [vts](const Track& v, int64_t t) { return v.ts == vts ? t : vts % v.ts == 0 ? t * (int64_t)(vts / v.ts) : (int64_t)llround((double)t * vts / v.ts); };
    // ffmpeg and Chromium start each clip at the decode time of its first shown picture in file order, not at its show time.
    // Decode times are free to move, so every clip gets the same distance between the two
    std::vector<int64_t> lead(clips.size()); int64_t most = INT64_MIN;
    for (size_t i = 0; i < clips.size(); i++) { const Movie& m = *clips[i].m; const Track& v = m.vt(); int64_t p = m.frame(clips[i].S).pts; int k = keyFor(v, v.vis0 + clips[i].S); while (v.s[k].pts < p) k++; lead[i] = scale(v, p) - scale(v, v.s[k].dts); most = std::max(most, lead[i]); }
    for (int ci = 0; ci < (int)clips.size(); ci++) {
        const Movie& m = *clips[ci].m; int S = clips[ci].S, E = clips[ci].E; const Track& v = m.vt(); int64_t early = most - lead[ci];
        auto sc = [&](int64_t t) { return scale(v, t); };
        int64_t t0 = sc(m.frame(S).pts), t1 = sc(m.frameEnd(E));
        int k = keyFor(v, v.vis0 + S), z = k;
        for (int i = S; i <= E; i++) z = std::max(z, (int)v.ord[v.vis0 + i]);
        size_t vb = ct[0].s.size(); int64_t pre = std::min(t0, sc(v.s[k].pts)), lo = INT64_MAX, hi = t1;
        for (int i = k; i <= z; i++) {
            CutSample q; (Sample&)q = v.s[i]; q.src = ci; int64_t e = sc(q.pts + q.dur), de = sc(q.dts + q.dur); q.pts = sc(q.pts); q.dts = sc(q.dts); q.dur = (uint32_t)(de - q.dts); q.dts -= early; de -= early;
            if (mixed && q.key) { q.head = true; q.size += (uint32_t)heads[ci].size(); }
            ct[0].shift = std::max(ct[0].shift, q.dts - q.pts); lo = std::min(lo, std::min(q.dts, q.pts)); hi = std::max(hi, std::max(e, de)); ct[0].s.push_back(q);
        }
        auto snd = soundOf(m); std::vector<size_t> ab(ct.size()); std::vector<int64_t> at0(ct.size());
        for (size_t ti = 1; ti < ct.size(); ti++) {
        const Track& t = *snd[ti - 1]; auto& c = ct[ti]; ab[ti] = c.s.size();
        int64_t a0 = llround((double)t0 * t.ts / vts), a1 = std::min<int64_t>(llround((double)t1 * t.ts / vts), t.endPts); at0[ti] = a0;
        // sound begins with the copied picture, and at least 80 ms early so the decoder is warmed up
        int64_t from = std::min<int64_t>(llround((double)pre * t.ts / vts), a0 - t.ts * 2 / 25);
        for (auto& s : t.s) {
            if (s.pts + s.dur <= from || s.pts >= a1) continue;
            CutSample q; (Sample&)q = s; q.src = ci;
            if (t.bpp && s.units == s.dur) {
                uint32_t skip = q.pts < from ? (uint32_t)(from - q.pts) / t.upp * t.upp : 0;
                q.off += (int64_t)(skip / t.upp) * t.bpp; q.pts += skip; q.dts += skip; q.units -= skip;
                if (q.pts + q.units > a1) q.units = std::min(q.units, (uint32_t)(a1 - q.pts + t.upp - 1) / t.upp * t.upp);
                q.dur = q.units; q.size = (q.units + t.upp - 1) / t.upp * t.bpp;
                if (!q.units) continue;
            }
            c.s.push_back(q);
        }
        soundEnd[ti] = -1;
        if (c.s.size() > ab[ti]) {
            lo = std::min(lo, (int64_t)floor((double)c.s[ab[ti]].pts * vts / t.ts)); hi = std::max(hi, (int64_t)ceil((double)(c.s.back().pts + c.s.back().dur) * vts / t.ts));
            soundEnd[ti] = std::min<int64_t>(a1, c.s.back().pts + c.s.back().dur);
        }
        }
        // move everything of this clip to its place
        int64_t by = place - lo; place = hi + by + 1;
        for (size_t i = vb; i < ct[0].s.size(); i++) { ct[0].s[i].pts += by; ct[0].s[i].dts += by; }
        ct[0].edits.push_back({ (t1 - t0) * mul, t0 + by });
        for (size_t ti = 1; ti < ct.size(); ti++) {
            auto& c = ct[ti]; int64_t ba = llround((double)by * c.ts / vts); for (size_t i = ab[ti]; i < c.s.size(); i++) { c.s[i].pts += ba; c.s[i].dts += ba; }
            c.edits.push_back({ (t1 - t0) * mul, at0[ti] + ba }); if (soundEnd[ti] >= 0) soundEnd[ti] += ba;
        }
    }
    for (size_t i = ct.size(); i-- > 0;) {
        auto& c = ct[i]; if (c.s.empty()) { ct.erase(ct.begin() + i); continue; }
        // file time starts with the track's first sample
        int64_t d = c.s[0].dts; for (auto& s : c.s) { s.pts -= d; s.dts -= d; }
        for (auto& e : c.edits) e.at += c.shift - d;
        if (!i) continue;
        // sound that ends before the picture, or begins after it
        auto& l = c.edits.back(); if (soundEnd[i] >= 0) l.len = std::min(l.len, (int64_t)llround((double)(soundEnd[i] - d - l.at) * mts / c.ts)); if (l.len <= 0 || soundEnd[i] < 0) c.edits.pop_back();
        if (!c.edits.empty() && c.edits[0].at < 0) {
            int64_t gap = std::min(c.edits[0].len, (int64_t)llround((double)-c.edits[0].at * mts / c.ts)), rest = c.edits[0].len - gap; c.edits[0] = { gap, -1 };
            if (rest > 0) c.edits.insert(c.edits.begin() + 1, { rest, 0 });
        }
        bool heard = false; for (auto& e : c.edits) heard |= e.at >= 0;
        if (!heard) ct.erase(ct.begin() + i);
    }
    // lay out the data in half second pieces, tracks interleaved by time
    struct Range { int src; bool head; int64_t off, n; }; std::vector<Range> copy; int64_t at = 0; std::vector<size_t> pos(ct.size());
    auto secs = [&](size_t i, size_t k) { return (double)ct[i].s[k].dts / ct[i].ts; };
    for (;;) {
        int b = -1; double bt = 0;
        for (size_t i = 0; i < ct.size(); i++) if (pos[i] < ct[i].s.size()) { double t = secs(i, pos[i]); if (b < 0 || t < bt) { b = (int)i; bt = t; } }
        if (b < 0) break;
        auto& c = ct[b]; size_t i = pos[b]; CutTrack::Chunk h = { i, 0, at };
        while (i < c.s.size() && c.s[i].desc == c.s[h.first].desc && (i == h.first || secs(b, i) < bt + 0.5)) {
            auto& s = c.s[i]; int64_t own = s.size;
            if (s.head) { int64_t hn = (int64_t)heads[s.src].size(); copy.push_back({ s.src, true, 0, hn }); own -= hn; }
            if (!copy.empty() && !copy.back().head && copy.back().src == s.src && copy.back().off + copy.back().n == s.off) copy.back().n += own; else copy.push_back({ s.src, false, s.off, own });
            at += s.size; i++;
        }
        h.n = i - h.first; pos[b] = i; c.chunks.push_back(h);
    }
    bool c64 = at > 0xf0000000ll;
    Out head; head.put(m.ftyp); size_t ft = head.b.size();
    writeMoov(head, m, ct, mts, 0, c64);
    int64_t base = head.b.size() + 16; head.b.resize(ft);
    writeMoov(head, m, ct, mts, base, c64);
    head.u32(1); head.put("mdat", 4); head.u64(at + 16);

    std::wstring part = path + L".part";
    HANDLE h = CreateFileW(part.c_str(), GENERIC_WRITE, 0, 0, CREATE_ALWAYS, FILE_ATTRIBUTE_NORMAL, 0);
    if (h == INVALID_HANDLE_VALUE) { err = L"Can't write to this folder."; return false; }
    Bytes buf(4 << 20); size_t fill = 0; bool ok = true; DWORD w; int64_t done = 0;
    auto flush = [&]() { if (fill && ok) { ok = WriteFile(h, buf.data(), (DWORD)fill, &w, 0) && w == fill; if (!ok) err = L"Writing failed. Is the disk full?"; } fill = 0; };
    ok = WriteFile(h, head.b.data(), (DWORD)head.b.size(), &w, 0) && w == head.b.size();
    if (!ok) err = L"Writing failed. Is the disk full?";
    for (auto& r : copy) {
        int64_t o = r.off, n = r.n;
        while (n && ok) {
            size_t q = (size_t)std::min<int64_t>(n, buf.size() - fill);
            if (r.head) memcpy(buf.data() + fill, heads[r.src].data() + o, q);
            else if (!clips[r.src].m->f.read(o, buf.data() + fill, q)) { ok = false; err = L"Reading the source failed."; break; }
            fill += q; o += q; n -= q; done += q;
            if (fill == buf.size()) { flush(); permille = (int)(done * 1000 / std::max<int64_t>(1, at)); }
            if (cancel) { ok = false; err = L"Canceled."; }
        }
        if (!ok) break;
    }
    flush(); CloseHandle(h);
    if (ok && !MoveFileExW(part.c_str(), path.c_str(), 0)) { ok = false; err = L"Can't create the output file."; }
    if (!ok) DeleteFileW(part.c_str());
    permille = 1000;
    return ok;
}
inline bool exportCut(const Movie& m, int S, int E, const std::wstring& path, std::atomic<int>& permille, std::atomic<bool>& cancel, std::wstring& err) {
    return exportCut(std::vector<ClipRef>{ { &m, S, E } }, path, permille, cancel, err);
}
