// midifile.h - Standard MIDI Files: writes the ones in music\ and reads them again for the player
#pragma once
#include <algorithm>
#include <cmath>
#include <cstdint>
#include <cstring>
#include <map>
#include <string>
#include <vector>

struct MidiEv { uint32_t tick = 0; uint8_t st = 0, a = 0, b = 0; std::string meta; };   // st 0xFF: meta event, a says which one

// ---- writing ----
struct MidiOut {
    static const int PPQ = 480;
    std::vector<std::vector<MidiEv>> tracks;
    int track(const std::string& name) { tracks.emplace_back(); if (!name.empty()) meta((int)tracks.size() - 1, 0, 3, name); return (int)tracks.size() - 1; }
    static uint32_t tick(double beat) { return (uint32_t)std::max(0.0, std::floor(beat * PPQ + .5)); }
    void ev(int t, double beat, int st, int a, int b = 0) { tracks[t].push_back({ tick(beat), (uint8_t)st, (uint8_t)std::clamp(a, 0, 127), (uint8_t)std::clamp(b, 0, 127), {} }); }
    void meta(int t, double beat, int kind, const std::string& d) { tracks[t].push_back({ tick(beat), 0xFF, (uint8_t)kind, 0, d }); }
    void tempo(double beat, double bpm) { const uint32_t us = (uint32_t)(60000000.0 / std::clamp(bpm, 8.0, 900.0) + .5); meta(0, beat, 0x51, { (char)(us >> 16), (char)(us >> 8), (char)us }); }
    void timeSig(double beat, int num, int den) { int p = 0; while ((1 << p) < den) p++; meta(0, beat, 0x58, { (char)num, (char)p, 24, 8 }); }
    void note(int t, int ch, double at, double len, int key, int vel) {
        if (key < 0 || key > 127) return;
        const uint32_t a = tick(at), b = std::max(a + 1, tick(at + len));
        tracks[t].push_back({ a, (uint8_t)(0x90 | ch), (uint8_t)key, (uint8_t)std::clamp(vel, 1, 127), {} });
        tracks[t].push_back({ b, (uint8_t)(0x90 | ch), (uint8_t)key, 0, {} });   // a note on without strength is a note off, and packs better
    }
    void bend(int t, int ch, double at, double semis, double range) { const int v = std::clamp((int)std::lround(8192 + semis / range * 8191), 0, 16383); ev(t, at, 0xE0 | ch, v & 127, v >> 7); }
    static int order(const MidiEv& e) { const int k = e.st & 0xF0; return e.st == 0xFF ? 0 : k == 0x90 && !e.b ? 1 : k == 0x90 ? 3 : 2; }
    std::vector<uint8_t> bytes() {
        std::vector<uint8_t> o; auto be = [](std::vector<uint8_t>& v, uint32_t x, int n) { while (n--) v.push_back((uint8_t)(x >> 8 * n)); };
        auto var = [](std::vector<uint8_t>& v, uint32_t x) { uint8_t b[5]; int n = 0; do b[n++] = x & 127; while (x >>= 7); while (n--) v.push_back(b[n] | (n ? 128 : 0)); };
        for (char c : std::string("MThd")) o.push_back(c);
        be(o, 6, 4); be(o, 1, 2); be(o, (uint32_t)tracks.size(), 2); be(o, PPQ, 2);
        for (auto& t : tracks) {
            std::stable_sort(t.begin(), t.end(), [](const MidiEv& a, const MidiEv& b) { return a.tick != b.tick ? a.tick < b.tick : order(a) < order(b); });
            std::vector<uint8_t> d; uint32_t at = 0; int run = -1;
            for (const auto& e : t) {
                var(d, e.tick - at); at = e.tick;
                if (e.st == 0xFF) { d.push_back(0xFF); d.push_back(e.a); var(d, (uint32_t)e.meta.size()); d.insert(d.end(), e.meta.begin(), e.meta.end()); run = -1; continue; }
                if (e.st != run) d.push_back(e.st);
                run = e.st; d.push_back(e.a);
                if ((e.st & 0xE0) != 0xC0) d.push_back(e.b);
            }
            for (int v : { 0, 0xFF, 0x2F, 0 }) d.push_back((uint8_t)v);
            for (char c : std::string("MTrk")) o.push_back(c);
            be(o, (uint32_t)d.size(), 4); o.insert(o.end(), d.begin(), d.end());
        }
        return o;
    }
};

// ---- reading ----
struct SongEv { double t; uint8_t st, a, b; };               // t: seconds from the start
struct Song {
    std::vector<SongEv> ev; double len = 0; std::string title, author; int notes = 0; bool ok = false; float gain = 1;   // gain: see songLevel in synth.h
};
static Song readMidi(const uint8_t* d, size_t n) {
    Song s; auto be = [&](size_t p, int k) { uint32_t v = 0; for (int i = 0; i < k; i++) v = v << 8 | (p + i < n ? d[p + i] : 0); return v; };
    if (n < 14 || memcmp(d, "MThd", 4)) return s;
    const int div = (int)be(12, 2); if (!div || div & 0x8000) return s;
    struct E { uint32_t tick; uint8_t st, a, b; uint32_t us; }; std::vector<E> all; uint32_t end = 0; int trk = 0;
    for (size_t p = 8 + be(4, 4); p + 8 <= n; trk++) {
        const size_t len = be(p + 4, 4), stop = std::min(n, p + 8 + len); const bool isTrack = !memcmp(d + p, "MTrk", 4); size_t q = p + 8; p = stop;
        if (!isTrack) continue;
        auto var = [&] { uint32_t v = 0; while (q < stop) { const uint8_t c = d[q++]; v = v << 7 | (c & 127); if (!(c & 128)) break; } return v; };
        uint32_t at = 0; uint8_t run = 0;
        while (q < stop) {
            at += var(); if (q >= stop) break;
            uint8_t c = d[q]; if (c & 128) q++; else c = run;
            if (c == 0xFF) {
                const uint8_t kind = q < stop ? d[q++] : 0; const size_t k = var(); if (q + k > stop) break;
                const std::string txt((const char*)d + q, k);
                if (kind == 0x51 && k == 3) all.push_back({ at, 0xFF, 0, 0, be(q, 3) });
                if (kind == 3 && !trk) s.title = txt;
                if (kind == 1 && !trk && s.author.empty()) s.author = txt;
                q += k; if (kind == 0x2F) break;
                continue;
            }
            if (c == 0xF0 || c == 0xF7) { q += var(); continue; }
            if (c < 0x80) break;
            run = c; E e = { at, c, 0, 0, 0 }; e.a = q < stop ? d[q++] : 0; if ((c & 0xE0) != 0xC0) e.b = q < stop ? d[q++] : 0;
            if ((c & 0xF0) == 0x80) { e.st = 0x90 | (c & 15); e.b = 0; }
            if ((e.st & 0xF0) == 0x90 && e.b) s.notes++;
            all.push_back(e);
        }
        end = std::max(end, at);
    }
    std::stable_sort(all.begin(), all.end(), [](const E& a, const E& b) { return a.tick < b.tick; });
    double t = 0, us = 500000; uint32_t at = 0;
    for (const E& e : all) {
        t += (e.tick - at) * us / div / 1e6; at = e.tick;
        if (e.st == 0xFF) us = e.us; else s.ev.push_back({ t, e.st, e.a, e.b });
    }
    s.len = t + (end - std::min(end, at)) * us / div / 1e6; s.ok = s.notes > 0; return s;
}
