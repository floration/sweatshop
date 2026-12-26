// openMovie: reads any file we know and works out which frames a player really shows.
#pragma once
#include "mkv.h"

// one picture track: the one with the most frames (others are cover art). All sound tracks stay
inline bool pickTracks(Movie& m) {
    size_t most = 0;
    for (int i = 0; i < (int)m.tracks.size(); i++) {
        const Track& t = m.tracks[i];
        if (t.type == 'v' && t.samples.size() > most) { most = t.samples.size(); m.video = i; }
        // the first sound track, but rather one that is switched on
        bool better = m.sound < 0 || (!(m.tracks[m.sound].flags & 1) && (t.flags & 1));
        if (t.type == 'a' && !t.samples.empty() && better) m.sound = i;
    }
    return m.video >= 0;
}

inline void findFrameStops(Movie& m) {
    const Track& v = m.vt();
    m.frameStops.resize(v.shown);
    for (int i = 0; i < v.shown; i++) {
        size_t next = v.firstShown + i + 1;
        const Sample& s = m.frame(i);
        int64_t stop = next < v.order.size() ? v.samples[v.order[next]].pts : s.pts + std::max(1u, s.dur);
        m.frameStops[i] = std::min(stop, v.endPts);
    }
    // what follows the last frame of a joined clip is padding
    for (auto& p : m.parts) m.frameStops[p.last] = std::min(m.frameStops[p.last], p.end);
}

inline void findShownFrames(Movie& m) {
    Track& v = m.tracks[m.video];
    int n = (int)v.samples.size();
    v.order.resize(n);
    for (int i = 0; i < n; i++) v.order[i] = i;
    std::stable_sort(v.order.begin(), v.order.end(), [&](uint32_t a, uint32_t b) { return v.samples[a].pts < v.samples[b].pts; });

    auto pts = [&](int i) { return v.samples[v.order[i]].pts; };
    auto end = [&](int i) { return i + 1 < n ? pts(i + 1) : pts(i) + std::max(1u, v.samples[v.order[i]].dur); };
    auto slack = [&](int i) { return std::min<int64_t>(v.timescale / 500 + 1, (end(i) - pts(i)) / 2); };     // times get rounded
    int first = 0, stop = n;
    while (first < n - 1 && end(first) <= slack(first)) first++;
    if (v.endPts != INT64_MAX) while (stop > first + 1 && pts(stop - 1) >= v.endPts - slack(stop - 1)) stop--;
    v.firstShown = first;
    v.shown = stop - first;

    // files joined before: which frames belong to which clip
    for (auto& e : v.edits) {
        int from = first, to = stop;
        while (from < to) {
            int mid = (from + to) / 2;
            if (pts(mid) < e.first - v.timescale / 500 - 1) from = mid + 1; else to = mid;
        }
        int a = -1, z = -1;
        for (int i = from; i < stop && pts(i) < e.second; i++) {
            if (pts(i) < e.first - slack(i) || pts(i) >= e.second - slack(i)) continue;
            if (a < 0) a = i;
            z = i;
        }
        if (a >= 0) m.parts.push_back({ a - first, z - first, std::max(e.second, pts(z) + 1) });
    }
    findFrameStops(m);
    for (int i = 0; i < v.shown; i++) if (m.frame(i).key) m.keys.push_back(i);
}

inline bool openMovie(Movie& m, const std::wstring& path) {
    m.path = path;
    if (!m.file.open(path)) { m.err = L"Can't open the file."; return false; }
    uint8_t h[12] = {};
    m.file.read(0, h, (size_t)std::min<int64_t>(12, m.file.size));
    bool ok = false;
    switch (rd32(h + 4)) {
    case fcc("ftyp"): case fcc("moov"): case fcc("mdat"): case fcc("wide"): case fcc("free"): case fcc("skip"): ok = readMp4(m); break;
    default:
        if (rd32(h) == 0x1A45DFA3) ok = readMkv(m);
        else m.err = L"Not a mp4, mov, m4v, mkv or webm file.";
    }
    if (!ok) return false;
    if (!pickTracks(m)) { m.err = L"There is no video in this file."; return false; }
    for (auto& t : m.tracks) for (auto& s : t.samples) {
        if (s.off < 0 || s.off + s.size > m.file.size) { m.err = L"The file is cut off: part of its data is missing."; return false; }
        if (s.desc != 1) t.oneFormat = false;
    }
    findShownFrames(m);
    return true;
}
