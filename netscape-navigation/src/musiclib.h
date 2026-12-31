// musiclib.h - the .mid files of one genre in one piece, sorted so that it packs well: the times of all notes, then all their keys,
// then all their strengths and so on. tools\midimaker.cpp writes it, the music player reads it. No sound is lost: MidiOut makes
// the real .mid file out of it again.
// The program holds one such piece for every genre, and before them a list of all songs, so that nothing is unpacked before it is played.
// Both obj\z\music.raw and the packed resource are: how many pieces, how long each of them is, and the pieces (all numbers 4 bytes).
// The list has a line for every song: piece, folder, genre, file, title, composer, length in ms, level, demo, KB, with tabs between them.
#pragma once
#include "midifile.h"

struct MusicFile {
    std::string folder, genre, file, title, by;              // by: the composer, or the genre of a demo song
    MidiOut mid; double len = 0, level = 0; bool demo = false;   // level: how much louder it is played, 0: nobody has measured it
};
// The tracks of a .mid file as they are, with everything that is not a note, a control or a tempo left out
inline bool loadTracks(const std::vector<uint8_t>& d, MidiOut& m) {
    const size_t n = d.size(); if (n < 22 || memcmp(d.data(), "MThd", 4)) return false;
    auto be = [&](size_t p, int k) { uint32_t v = 0; for (int i = 0; i < k; i++) v = v << 8 | (p + i < n ? d[p + i] : 0); return v; };
    const int div = (int)be(12, 2); if (!div || div & 0x8000) return false;
    m.tracks.clear();
    for (size_t p = 8 + (size_t)be(4, 4); p + 8 <= n;) {
        const size_t stop = std::min(n, p + 8 + (size_t)be(p + 4, 4)); size_t q = p + 8; const bool ok = !memcmp(&d[p], "MTrk", 4); p = stop; if (!ok) continue;
        m.tracks.emplace_back(); auto& t = m.tracks.back(); uint32_t at = 0; uint8_t run = 0;
        auto var = [&] { uint32_t v = 0; while (q < stop) { const uint8_t c = d[q++]; v = v << 7 | (c & 127); if (!(c & 128)) break; } return v; };
        while (q < stop) {
            at += var(); if (q >= stop) break;
            const uint32_t tick = (uint32_t)((uint64_t)at * MidiOut::PPQ / div); uint8_t c = d[q]; if (c & 128) q++; else c = run;
            if (c == 0xFF) { const uint8_t kind = q < stop ? d[q++] : 0; const size_t k = var(); if (q + k > stop || kind == 0x2F) break; if (kind == 0x51 || kind == 0x58 || kind == 3 || kind == 1) t.push_back({ tick, 0xFF, kind, 0, std::string((const char*)&d[q], k) }); q += k; continue; }
            if (c == 0xF0 || c == 0xF7) { q += var(); continue; }
            if (c < 0x80) break;
            run = c; MidiEv e; e.tick = tick; e.st = c; e.a = q < stop ? d[q++] : 0; if ((c & 0xE0) != 0xC0) e.b = q < stop ? d[q++] : 0;
            if ((c & 0xF0) == 0x80) { e.st = 0x90 | (c & 15); e.b = 0; }
            t.push_back(e);
        }
    }
    return !m.tracks.empty();
}
class MusicPack {
    enum { NAMES, COUNTS, WHEN, KEYS, FORCE, LONG, CWHEN, CWHAT, STREAMS };
    std::vector<uint8_t> s[STREAMS]; size_t at[STREAMS] = {};
    void put(int k, uint32_t v) { while (v > 127) { s[k].push_back((uint8_t)(v | 128)); v >>= 7; } s[k].push_back((uint8_t)v); }
    uint32_t get(int k) { uint32_t v = 0; for (int sh = 0; at[k] < s[k].size() && sh < 35; sh += 7) { const uint8_t c = s[k][at[k]++]; v |= (uint32_t)(c & 127) << sh; if (!(c & 128)) break; } return v; }
    void put(const std::string& t) { put(COUNTS, (uint32_t)t.size()); s[NAMES].insert(s[NAMES].end(), t.begin(), t.end()); }
    std::string text() { const size_t n = std::min((size_t)get(COUNTS), s[NAMES].size() - at[NAMES]); std::string t(s[NAMES].begin() + at[NAMES], s[NAMES].begin() + at[NAMES] + n); at[NAMES] += n; return t; }
public:
    std::vector<uint8_t> pack(const std::vector<MusicFile>& all) {
        put(COUNTS, (uint32_t)all.size());
        for (const MusicFile& f : all) {
            put(f.folder); put(f.file); put(f.title); put(f.by); put(COUNTS, (uint32_t)(f.len * 1000)); put(COUNTS, (uint32_t)(f.level * 100));put(COUNTS, f.demo); put(COUNTS, (uint32_t)f.mid.tracks.size());
            for (const auto& t : f.mid.tracks) {
                struct N { uint32_t a, b; uint8_t st, key, vel; }; std::vector<N> notes; std::vector<const MidiEv*> rest;
                for (const MidiEv& e : t) {
                    if ((e.st & 0xF0) != 0x90) { rest.push_back(&e); continue; }
                    if (e.b) { notes.push_back({ e.tick, e.tick + 1, e.st, e.a, e.b }); continue; }
                    for (size_t i = notes.size(); i-- > 0;) if (notes[i].key == e.a && notes[i].st == e.st) { notes[i].b = std::max(notes[i].a + 1, e.tick); break; }
                }
                put(COUNTS, (uint32_t)notes.size()); put(COUNTS, (uint32_t)rest.size()); put(COUNTS, notes.empty() ? 0 : notes[0].st & 15); uint32_t was = 0;
                for (const N& n : notes) { put(WHEN, n.a - was); was = n.a; s[KEYS].push_back(n.key); s[FORCE].push_back(n.vel); put(LONG, n.b - n.a); }
                was = 0; for (const MidiEv* e : rest) { put(CWHEN, e->tick - was); was = e->tick; s[CWHAT].push_back(e->st); s[CWHAT].push_back(e->a); if (e->st == 0xFF) put(e->meta); else s[CWHAT].push_back(e->b); }
            }
        }
        std::vector<uint8_t> o; for (auto& v : s) { for (int i = 0; i < 4; i++) o.push_back((uint8_t)(v.size() >> 8 * i)); } for (auto& v : s) o.insert(o.end(), v.begin(), v.end()); return o;
    }
    std::vector<MusicFile> unpack(const std::vector<uint8_t>& d) { std::vector<MusicFile> all; each(d, [&](MusicFile& f) { all.push_back(std::move(f)); }); return all; }
    // one song after the other, so that not all of them have to be in the memory unpacked
    template <class F> void each(const std::vector<uint8_t>& d, F take) {
        size_t p = STREAMS * 4; if (d.size() < p) return;
        for (int k = 0; k < STREAMS; k++) { size_t n = 0; for (int i = 0; i < 4; i++) n |= (size_t)d[k * 4 + i] << 8 * i; if (p + n > d.size()) return;s[k].assign(d.begin() + p, d.begin() + p + n); p += n; }
        auto byte = [&](int k) { return at[k] < s[k].size() ? s[k][at[k]++] : (uint8_t)0; };
        const uint32_t count = std::min(get(COUNTS), 4096u);
        for (uint32_t i = 0; i < count; i++) {
            MusicFile f; f.folder = text(); f.file = text(); f.title = text(); f.by = text(); f.len = get(COUNTS) / 1000.0; f.level = get(COUNTS) / 100.0;f.demo = get(COUNTS) != 0; f.mid.tracks.resize(std::min(get(COUNTS), 256u));
            for (auto& t : f.mid.tracks) {
                const uint32_t notes = get(COUNTS), rest = get(COUNTS); const uint8_t st = 0x90 | (get(COUNTS) & 15); uint32_t was = 0; t.reserve((size_t)notes * 2 + rest);
                for (uint32_t k = 0; k < notes && at[KEYS] < s[KEYS].size(); k++) { was += get(WHEN); const uint8_t key = byte(KEYS), vel = byte(FORCE); const uint32_t len = get(LONG); t.push_back({ was, st, key, vel, {} }); t.push_back({ was + len, st, key, 0, {} }); }
                was = 0; for (uint32_t k = 0; k < rest && at[CWHAT] < s[CWHAT].size(); k++) { MidiEv e; e.tick = was += get(CWHEN); e.st = byte(CWHAT); e.a = byte(CWHAT); if (e.st == 0xFF) e.meta = text(); else e.b = byte(CWHAT); t.push_back(e); }
            }
            take(f);
        }
    }
};
