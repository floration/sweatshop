// compose.h - writes more songs for every genre. The first song of a genre is written by hand (music\songs) and shows how the genre
// goes: who plays, how the drums and the bass move, how long a part is. music\styles says how fast the genre can be, which chords it
// likes, and what the other songs are called. From that this makes new ones: other chords, other tunes, another groove, another order.
// What comes out is a song text like the ones made by hand, and songs.h makes the MIDI file. The same title always gives the same song.
// Only tools\midimaker.cpp uses this.
#pragma once
#include "songs.h"

namespace compose {
typedef std::string str;
template <class T> using Vec = std::vector<T>;

struct Dice {
    uint64_t s = 1469598103934665603ull;
    explicit Dice(const str& seed) { for (unsigned char c : seed) { s ^= c; s *= 1099511628211ull; } if (!s) s = 1; for (int k = 0; k < 8; k++) next(); }
    uint32_t next() { s ^= s << 13; s ^= s >> 7; s ^= s << 17; return (uint32_t)(s * 2685821657736338717ull >> 32); }
    int i(int n) { return n > 0 ? (int)(next() % (uint32_t)n) : 0; }
    double f() { return next() / 4294967296.0; }
    bool p(double q) { return f() < q; }
    template <class V> const typename V::value_type& of(const V& v) { return v[(size_t)i((int)v.size())]; }
    template <class V> void mix(V& v) { for (size_t k = v.size(); k > 1; k--) std::swap(v[k - 1], v[(size_t)i((int)k)]); }
};

// ------------------------------------------------------------------ the chords a genre likes, all in C. mode: the scale of the tunes over them
struct Family { const char *name, *mode, *all; };
static const Family FAMILY[] = {
    { "minpop", "m", "Cm|Ab|Eb|Bb; Cm|Fm|Ab|Bb; Ab|Bb|Cm|Cm; Cm|Eb|Bb|Fm; Cm|Gm|Ab|Eb; Fm|Cm|Ab|Bb; Cm|Bb|Ab|Bb; Ab|Eb|Bb|Cm; Cm|Ab|Fm|G; Cm|Bb|Eb|Ab; Fm|Ab|Cm|Bb; Cm|Eb|Ab|Bb; Ab|Fm|Cm|Bb; Cm|Fm|Bb|Eb; Cm|Cm|Ab|Bb; Eb|Bb|Cm|Ab; Fm|Bb|Eb|Cm; Cm|Gm|Fm|G; Ab|Cm|Bb|Gm; Cm|Ab|Bb|Gm; Fm|Fm|Cm|Cm; Cm|Eb|Fm|Ab; Ab|Bb|Gm|Cm; Cm|Fm|Cm|G" },
    { "majpop", "", "C|G|Am|F; C|F|G|F; F|G|Am|C; C|Am|F|G; F|C|G|Am; C|Em|F|G; Am|F|C|G; C|G|F|C; C|Dm|F|G; F|Am|G|C; C|Em|Am|F; C|G|Dm|F; F|G|C|Am; C|Am|Dm|G; C|F|Am|G; Dm|G|C|Am; F|C|Dm|Am; C|C|F|G; Am|G|F|G; C|G/B|Am|F; F|G|Em|Am; C|F|Dm|G; Am|Em|F|C; C|Bb|F|C" },
    { "minloop", "m", "Cm|Cm|Cm|Bb; Cm|Cm|Ab|Ab; Cm|Cm|Fm|Cm; Cm|Cm|Cm|Eb; Cm|Cm|Bb|Cm; Cm|Fm|Cm|Cm; Cm|Cm|Gm|Cm; Cm|Cm|Ab|Bb; Cm|Cm|Cm|Fm; Cm|Eb|Cm|Bb; Cm|Cm|Eb|Fm; Cm|Bb|Cm|Cm; Cm|Cm|Cm|Ab; Cm|Cm|Fm|Fm; Cm|Gm|Cm|Fm; Cm|Cm|Cm|Gm; Cm|Ab|Cm|Bb; Cm|Cm" },
    { "phr", "phr", "Cm|Cm|Db|Db; Cm|Db|Cm|Cm; Cm|Db|Cm|Bbm; Cm|Cm|Ab|Db; Cm|Bbm|Db|Cm; Cm|Ab|Db|Cm; Cm|Cm|Cm|Db; Cm|Eb|Db|Cm; Cm|Fm|Db|Cm; Cm|Cm|Bbm|Db; Cm|Db|Eb|Db; Cm|Cm|Db|Bbm; Cm|Db|Ab|Bbm; Cm|Cm|Fm|Db; Ab|Ab|Cm|Db; Cm|Eb|Fm|Db; Cm|Cm|Eb|Db; Fm|Db|Cm|Cm" },
    { "min7", "m", "Cm7|Fm7|Abmaj7|G7; Cm9|Abmaj7|Fm9|Bb7; Fm9|G7#9|Cm9|Cm9; Abmaj7|G7|Cm9|Eb; Cm7|Bb|Abmaj7|Bb; Cm9|Cm9|Fm9|Fm9; Cm7|Ebmaj7|Fm7|Gm7; Abmaj7|Bb|Cm7|Gm7; Fm7|Gm7|Cm7|Cm7; Cm7|Gm7|Abmaj7|Fm7; Cm9|Fm9|Bb7|Ebmaj7; Fm7|Bb7|Ebmaj7|Abmaj7; Cm7|Cm7|Abmaj7|G7#9; Abmaj7|Gm7|Fm7|Gm7; Ebmaj7|Dm7b5|Cm7|Bb; Cm9|Abmaj7|Cm9|G7; Fm9|Cm9|Fm9|G7; Cm7|Fm7|Cm7|Gm7" },
    { "min9", "m", "Cm9|Fm9|Cm9|G7#9; Fm9|Bb13|Ebmaj9|Abmaj7; Abmaj9|G7#9|Cm9|Cm9; Cm9|Cm9|Abmaj9|Gm7; Fm9|Cm9|Abmaj9|G7; Cm9|Bb|Abmaj9|Gm7; Dm7b5|G7b9|Cm9|Cm9; Abmaj9|Fm9|Cm9|Bb; Cm9|Ebmaj9|Fm9|Gm7; Fm9|Gm7|Abmaj9|Bb; Cm11|Cm11|Fm9|Fm9; Ebmaj9|Cm9|Fm9|G7#9; Abmaj9|Bb|Gm7|Cm9; Cm9|Gm7|Fm9|Abmaj7; Cm9|Abmaj9; Fm9|G7b9|Cm9|Eb9; Abmaj9|Ebmaj9|Fm9|Cm9" },
    { "maj7", "", "Cmaj7|Am7|Dm7|G7; Fmaj7|Em7|Dm7|Cmaj7; Fmaj7|G|Em7|Am7; Dm9|G13|Cmaj9|Am9; Cmaj9|Fmaj9|Cmaj9|Fmaj9; Fmaj9|Em7|Am9|G; Am7|Dm7|Fmaj7|G; Cmaj7|Em7|Fmaj7|Fm6; Fmaj7|Cmaj7|Dm7|Am7; Am9|Fmaj7|Cmaj7|G; Dm7|Em7|Fmaj7|G7sus4; Cmaj7|Bbmaj7|Fmaj7|G; Fmaj9|Am9|Dm9|Cmaj9; Cmaj9|Dm9|Em7|Fmaj9; Fmaj7|Fm6|Cmaj7|Am7; Em7|Am7|Dm7|G7; Dm9|Cmaj9|Fmaj9|Em7; Am9|G|Fmaj7|Em7" },
    { "funk", "mix", "C9|C9|C9|F9; C9|F9|C9|F9; C7|C7|Bb|F; C9|C9|F9|G7#9; C7|Eb|F|C7; C9|C9|Bb9|C9; Gm7|C9|Gm7|C9; C9|C9|C9|C9; C7|F7|C7|G7; F9|C9|F9|C9; C9|Gm7|F9|C9; C7|C7|F7|Bb; C13|C13|F13|F13; C9|Bb|F|C9" },
    { "dor", "dor", "Cm7|F7|Cm7|F7; Cm9|Cm9|F13|F13; Cm7|Dm7|Ebmaj7|F; Cm9|Bb|F|Cm9; Cm7|Ebmaj7|F|Cm7; Cm9|F9|Bbmaj7|Ebmaj7; Cm7|Gm7|F|F; Ebmaj7|F|Cm7|Cm7; Cm7|Cm7|Dm7|Ebmaj7; Cm9|Gm7|Ebmaj7|F; Cm7|Bb|Cm7|F; Cm|F|Bb|Cm; Cm7|F7|Ebmaj7|Dm7" },
    { "dorvamp", "dor", "Cm7|Cm7|Cm7|F7; Cm7|F7|Cm7|F7; Cm7|Cm7|Bb|Cm7; Cm7|Cm7|F7|F7; Cm7|Bb|F7|Cm7; Cm|Cm|Gm|Cm; Cm7|Cm7|Gm7|F7; Cm7|Eb|F7|Cm7; Cm7|Cm7|Cm7|Bb; Cm7|Gm7|Cm7|F7; Cm|Bb|Cm|Gm; Cm7|Cm7" },
    { "dormix", "mix", "C|Bb|C|C; C|Bb|F|C; C|C|Bb|F; C|Gm|F|C; C|C|F|Bb; C|F|Bb|C; C|Bb|Gm|C; C|C|Bb|C; F|C|Bb|C; C|Gm|Bb|F; C|F|C|Bb; Bb|F|C|C; C|C|Gm|F" },
    { "latinmin", "hm", "Cm|Fm|G7|Cm; Cm|G7|G7|Cm; Cm|Cm|Fm|G7; Fm|Cm|G7|Cm; Cm|Ab|G7|Cm; Cm|G7|Cm|G7; Cm|Fm|Cm|G7; Ab|G7|Cm|Cm; Cm|Cm|G7|Cm; Fm|G7|Cm|Ab; Cm|Fm|Ab|G7; Fm|Fm|G7|G7; Cm|G7|Fm|G7; Cm|Fm|G7|G7" },
    { "latinmaj", "", "C|F|G7|C; C|G7|G7|C; C|Am|Dm|G7; F|C|G7|C; C|C|G7|G7; C|F|C|G7; C|Dm|G7|C; Dm|G7|C|A7; C|C7|F|G7; F|G7|Em|Am; C|F|G|F; C|G7|C|G7; Am|Dm|G7|C; C|F|Dm|G7" },
    { "latin7", "dor", "Cm7|F9|Cm7|F9; Cm7|Fm7|Bb7|Ebmaj7; Cm9|Cm9|F9|F9; Cm7|Ab7|G7|Cm7; Dm7b5|G7b9|Cm7|Cm7; Cm7|Cm7|Dm7b5|G7b9; Fm7|Bb7|Ebmaj7|G7b9; Cm7|Bb7|Ab7|G7; Cm7|F7|Bbmaj7|G7; Cm9|Dm7|Ebmaj7|Dm7; Ebmaj7|Dm7b5|G7b9|Cm7; Cm7|Gm7|Cm7|F9" },
    { "epic", "hm", "Cm|Ab|Fm|G; Cm|Fm|G|Cm; Cm|Eb|Ab|G; Cm|Cm|Fm|G; Fm|Cm|G|Cm; Ab|Fm|G|Cm; Cm|G|Ab|Fm; Cm|Fm|Ab|G; Cm|Ab|Eb|G; Ab|G|Cm|Cm; Cm|G|Cm|Ab; Fm|G|Ab|G; Cm|G/B|Fm|G; Eb|G|Cm|Fm" },
    { "rock5", "mix", "C5|Bb5|F5|C5; C5|C5|F5|Bb5; C5|F5|Bb5|F5; C5|Eb5|F5|C5; C5|Bb5|C5|F5; F5|C5|Bb5|C5; C5|C5|Bb5|F5; C5 F5|C5|Bb5 F5|C5; C5|G5|Bb5|F5; Bb5|F5|C5|C5; C5|F5|C5|G5; C5|Eb5|Bb5|F5; C5|Bb5|Eb5|F5; C5|C5|G5|F5" },
    { "punk5", "", "C5|F5|G5|F5; C5|G5|A5|F5; C5|A5|F5|G5; F5|C5|G5|A5; C5|F5|C5|G5; A5|F5|C5|G5; C5|E5|F5|G5; F5|G5|C5|A5; C5|C5|F5|G5; C5|G5|F5|G5; A5|G5|F5|G5; C5|D5|F5|G5; F5|A5|G5|C5; C5|F5|A5|G5; C5|E5|A5|F5" },
    { "metal5", "m", "C5|C5|Ab5|Bb5; C5|Ab5|Eb5|Bb5; C5|Eb5|F5|Ab5; C5|C5|F5|G5; Ab5|Bb5|C5|C5; C5|Bb5|Ab5|G5; F5|Ab5|C5|Bb5; C5|C5|Eb5|F5; C5|G5|Ab5|F5; C5|F5|Eb5|Bb5; Ab5|Eb5|F5|G5; C5|C5|Bb5|Ab5; C5|Ab5|F5|G5; C5|Eb5|Ab5|Bb5; F5|C5|Ab5|Bb5" },
    { "metalphr", "phr", "C5|C5|Db5|C5; C5|Db5|C5|Bb5; C5|C5|Eb5|Db5; C5|C5|C5|Db5; C5|Ab5|Db5|C5; C5|Db5|Eb5|Db5; C5|C5|Db5|Eb5; C5|F5|Db5|C5; C5|Bb5|Db5|C5; C5|C5|Ab5|Db5; C5|Eb5|C5|Db5; C5|C5|Bb5|Db5; Db5|C5|Db5|Eb5; C5|C5|F5|Db5" },
    { "blues5", "mpen", "C5|C5|Eb5|F5; C5|C5|F5|C5; C5|Bb5|C5|Eb5; C5|C5|C5|Bb5; C5|Eb5|F5|Eb5; C5|C5|G5|F5; C5|F5|Eb5|C5; C5|C5|Bb5|F5; C5|Eb5|C5|F5; C5|C5|Eb5|Bb5" },
    { "groove1", "mix", "C|C|C|C|F|F|C|C; C|C|C|C; C|C|C|C|Bb|Bb|C|C; C|C|F|F; C|C|C|Bb; C|C|C|C|G|G|C|C; C|C|Bb|Bb; C|C|C|F; C|C|F|C; C|C|C|C|F|Bb|C|C; C|C|G|F; C|C|C|C|Bb|F|C|C" },
    { "blues12", "woe", "C7|C7|C7|C7|F7|F7|C7|C7|G7|F7|C7|G7; C7|F7|C7|C7|F7|F7|C7|C7|G7|F7|C7|G7; C7|C7|C7|C7|F7|F7|C7|C7|G7|G7|C7|C7; C7|F7|C7|C7|F7|F7|C7|A7|Dm7|G7|C7|G7; Cm7|Cm7|Cm7|Cm7|Fm7|Fm7|Cm7|Cm7|Ab7|G7|Cm7|G7; C7|C7|C7|C7|F7|F7|C7|C7|G7|F7|C7|C7; C7|F7|C7|C7|F7|F7|C7|C7|Ab7|G7|C7|G7; Cm7|Fm7|Cm7|Cm7|Fm7|Fm7|Cm7|Cm7|G7|Fm7|Cm7|G7; C7|C7|F7|C7|F7|F7|C7|C7|G7|F7|C7|G7; C7|G7|C7|C7|F7|F7|C7|C7|G7|F7|C7|G7; C7|C7|C7|C7|F7|Fm7|C7|A7|D7|G7|C7|G7; C7|F7|C7|C7|F7|G7|C7|C7|G7|F7|C7|F7" },
    { "blues8", "mix", "C|C|F7|C|G7|F7|C|G7; C|C|C|C|F7|F7|C|G7; C7|F7|C7|G7|C7|F7|G7|C7; C|C|F|F|C|G7|C|C; C|C7|F7|F7|C|G7|C|G7; C|C|G7|G7|F7|F7|C|G7; C7|C7|F7|C7|C7|G7|C7|G7; C|Bb|C|C|F7|G7|C|G7; F7|C|F7|C|D7|D7|G7|G7; C|F7|C|C|G7|G7|F7|C; C|C|C|G7|C|F7|G7|C; C7|C7|F7|F7|G7|F7|C7|G7" },
    { "folk", "", "C|F|C|G7; C|C|F|G; C|F|G|C; C|G|F|C; F|C|G|C; C|Am|F|G; C|F|C|G; C|C|G|C; C|G|C|F; Am|F|C|G; C|Em|F|C; C|F|Am|G; C|C|F|C|G|G|F|C; C|F|C|C|F|C|G|C; Dm|F|C|G; F|G|C|Am" },
    { "folkmin", "dor", "Cm|Bb|Cm|Cm; Cm|Bb|Cm|Gm; Cm|Eb|Bb|Cm; Cm|Bb|Eb|Bb; Cm|Gm|Bb|Cm; Cm|Cm|Bb|Bb; Eb|Bb|Cm|Cm; Cm|F|Cm|Bb; Cm|Bb|Gm|Cm; Eb|Bb|Cm|Gm; Cm|Bb|Cm|Bb Cm; Cm|Eb|F|Cm; Cm|Gm|Cm|Bb; Bb|Bb|Cm|Cm" },
    { "doowop", "", "C|Am|F|G7; C|Am|Dm|G7; C|Am|Dm7|G7; C|Em|F|G7; C|C7|F|Fm; C|Am|F|Fm; C|F|C|G7; Am|F|G7|C; F|Fm|C|A7; C|E7|Am|F; C|C|F|G7; C|Em|Am|G7; F|G7|C|Am" },
    { "gospel", "", "C|C7|F|Fdim7; C|E7|Am|C7; F|F#dim7|C/G|A7; Dm7|G7|C|C7; C|G/B|Am7|D7; F|C|Dm7|G7sus4; C|F|C|G7; C/E|F|G7sus4|C; Am7|D7|Gm7|C7; F|Em7|Dm7|C; C|C7|F|G7; F|G7|Em7|Am7; C|Am7|D7|G7" },
    { "jazzmaj", "", "Cmaj7|A7|Dm7|G7; Cmaj9|Fmaj7|Em7|A7; Dm7|G7|Em7|A7; C6|Cdim7|Dm7|G7; Fmaj7|Fm6|Em7|A7; Cmaj7|Dm7|Em7|A7; Cmaj7|C7|Fmaj7|Fm6; C6|Am7|D7|G7; Cmaj7|Am7|Dm7|G7|Em7|A7|Dm7|G7; Dm7|G7|Cmaj7|Cmaj7|Fmaj7|Bm7b5|E7|Am7; C6|C6|D7|D7|Dm7|G7|C6|G7; Fmaj7|F#dim7|C/G|A7|Dm7|G7|C6|G7; Cmaj7|Em7|Fmaj7|G7; Am7|D7|Dm7|G7; C6|E7|A7|A7|D7|G7|C6|C6" },
    { "jazzmin", "hm", "Cm6|Fm6|G7|Cm6; Cm9|Dm7b5|G7b9|Cm9; Cm7|Ab7|G7|Cm7; Fm7|Bb7|Ebmaj7|Abmaj7|Dm7b5|G7b9|Cm6|Cm6; Cm6|Cm6|D7|G7; Cm7|Fm7|Dm7b5|G7; Cm9|Abmaj7|Dm7b5|G7b9; Fm6|Cm6|G7|Cm6; Ebmaj7|Abmaj7|Dm7b5|G7; Cm7|C7|Fm7|Fm7|Dm7b5|G7|Cm7|G7; Cm6|G7|Cm6|G7; Cm9|Cm9|Fm9|Fm9|Dm7b5|G7b9|Cm9|Cm9; Abmaj7|G7|Cm6|Cm6; Cm6|Eb|Ab7|G7" },
    { "bebop", "", "Cmaj7 A7|Dm7 G7|Em7 A7|Dm7 G7; Cmaj7|Fm7 Bb7|Cmaj7|A7|Dm7|G7|C6|G7; Dm7 G7|Cmaj7|Cm7 F7|Bbmaj7|Bbm7 Eb7|Abmaj7|Dm7 G7|C6; Cmaj7 A7|Dm7 G7|Cmaj7 A7|Dm7 G7|C7|F6|Dm7 G7|C6; Cmaj7|Bm7b5 E7|Am7 D7|Gm7 C7|F7|Fm7|Em7 A7|Dm7 G7; Em7 A7|Dm7 G7|Cmaj7|Cmaj7; Fmaj7|Bb7|Cmaj7|A7|D7|D7|Dm7|G7; C6|C6|A7|A7|D7|D7|Dm7|G7; Dm7|G7|Dm7|G7|Em7|A7|D7|G7; Cmaj7 C7|F6 Fm6|Em7 A7|D7 G7; Cmaj7|Ebmaj7|Abmaj7|Dm7 G7; Am7|D7|Gm7|C7|Fmaj7|Bb7|Em7 A7|Dm7 G7" },
    { "wild", "woe", "Cm7|Gb7|F7|B7; Cm7|Db7|Cm7|Ab7; F#m7|Cm7|Eb7|A7; Cm7|E7|Bb7|Db7; Cm7|Cm7|Gb7|Gb7; Bb7|A7|Ab7|G7; Cm7|Ebm7|F#m7|Am7; Cm7|D7|Cm7|Db7; Eb7|Cm7|Gb7|F7; Cm7|B7|Bb7|A7; G7|Db7|Cm7|Cm7; F7|Cm7|Ab7|D7" },
    { "reggae", "m", "Cm|Fm|Cm|Fm; Cm|Bb|Cm|Bb; Cm|Fm|Gm|Cm; Cm|Cm|Fm|Fm; Cm|Eb|Bb|Cm; Cm|Ab|Bb|Cm; Cm|Gm|Cm|Gm; Fm|Cm|Fm|Cm; Cm|Bb|Ab|Bb; Cm|Cm|Bb|Bb; Cm|Fm|Bb|Eb; Ab|Bb|Cm|Cm; Cm|Cm|Gm|Fm" },
    { "reggaemaj", "", "C|F|C|G; C|F|G|F; C|Dm|C|Dm; C|Am|F|G; C|C|F|F; F|G|C|C; C|Em|Dm|G; C|G|Am|F; C|F|Dm|G; C|Dm|F|G; C|C|Dm|G; C|Am|Dm|G; F|C|G|C" },
    { "hij", "hij", "C|C|Fm|C; C|Bbm|C|C; C|Fm|Bbm|C; C|C|Bbm|C; Fm|Fm|C|C; C|Db|C|C; C|Db|Bbm|C; Fm|Bbm|C|C; C|C|Db|C; C|Fm|C|Bbm; C|C|Fm|Fm|Bbm|Bbm|C|C; C|C|C|C|Fm|Bbm|C|C; Fm|C|Bbm|C; C|Db|Fm|C" },
    { "drone", "mix", "C5|C5|C5|C5; C5|C5|C5|G5; C5|C5|F5|C5; C5|C5|Bb5|C5; C5|C5; C5|G5|C5|C5; C5|F5|C5|C5; C5|C5|C5|F5; C5|Bb5|C5|C5; C5|C5|G5|C5; C5|C5|C5|Bb5; C5|C5|F5|F5" },
    { "lyd", "lyd", "Cmaj7|D|Cmaj7|Bm7; Cmaj9|Cmaj9|D|D; Cmaj7|Em7|D|Cmaj7; Am7|D|Cmaj7|Cmaj7; Cmaj9|Bm7|Am7|D; Cmaj7#11|Cmaj7#11|Em7|Em7; Em7|D|Cmaj7|Cmaj7; Cmaj9|Gmaj7|Am7|D; Cmaj7|Cmaj7|Bm7|Em7; Cmaj9|Am7|Em7|D; Gmaj7|D|Cmaj9|Cmaj9; Cmaj7|D|Em7|Bm7" },
    { "slow", "", "Cmaj9|Cmaj9|Fmaj9|Fmaj9; Am9|Am9|Fmaj7|Fmaj7; Fmaj9|Fmaj9|Cmaj9|Cmaj9; Cmaj9|G|Fmaj9|Fmaj9; Cmaj7|Em7|Fmaj7|Fmaj7; Dm9|Dm9|Fmaj7|Cmaj9; Fmaj7|Em7|Fmaj7|Cmaj9; Am9|Em7|Fmaj9|Cmaj7; Cmaj9|Fmaj9|Am9|Fmaj9; Fmaj9|Am9|Cmaj9|G; Cmaj9|Dm9|Cmaj9|Fmaj9; Em7|Fmaj9|Em7|Am9" },
    { "oompah", "", "C|G7|G7|C; C|C|G7|C; C|F|G7|C; F|C|G7|C; C|C|F|C|G7|G7|C|C; C|G7|C|G7|F|C|G7|C; F|F|C|C|G7|G7|C|C; C|C|G7|G7|G7|G7|C|C; C|A7|D7|G7; C|C7|F|F|C|G7|C|C; C|C|D7|G7; G7|C|G7|C; F|C|D7|G7|C|F|G7|C" },
    { "anda", "phr", "Fm|Eb|Db|C; Cm|Db|Cm|C; C|Db|C|C; Fm|Db|Eb|C; C|Db|Eb|Db; Ab|Eb|Db|C; Fm|Fm|Db|C; C|Fm|Db|C; Db|C|Db|C; Bbm|Fm|Db|C; Bbm|Ab|Db|C; Fm|Eb|Fm|C; C|Bbm|Db|C" },
    { "mariachi", "", "C|C|G7|G7|G7|G7|C|C; C|C|F|F|G7|G7|C|C; F|F|C|C|G7|G7|C|C; C|G7|C|G7|F|G7|C|C; C|C|C|G7|G7|G7|G7|C; C|C7|F|F|C|G7|C|C; G7|G7|C|C|G7|G7|C|C; F|C|G7|C|F|C|G7|C; C|Am|Dm|G7|C|Am|G7|C; C|C|Dm|G7|Dm|G7|C|C; C|F|C|G7|C|F|G7|C; F|G7|C|A7|Dm|G7|C|C" },
    { "mpen", "mpen", "Cm|Fm|Gm|Cm; Cm|Bb|Fm|Cm; Cm|Cm|Fm|Gm; Fm|Cm|Gm|Cm; Cm|Eb|Fm|Cm; Cm|Gm|Fm|Cm; Fm|Fm|Cm|Gm; Cm|Fm|Bb|Eb; Eb|Bb|Cm|Cm; Cm|Fm|Cm|Gm; Cm|Eb|Bb|Cm; Fm|Gm|Cm|Cm" },
    { "pel", "pel", "Cm; Cm|Cm|Cm|Db; Cm|Db; Cm|Cm|Ab|Cm; Cm|Cm; Cm|Ab|Db|Cm; Cm|Cm|Db|Cm; Cm|Db|Ab|Cm; Ab|Cm|Db|Cm; Cm|Ab|Cm|Db; Cm|Cm|Ab|Db; Db|Cm|Ab|Cm" },
    { "pen", "pen", "C5|F5|G5|C5; C5|G5|C5|G5; C5|C5|G5|C5; Am|G5|C5|C5; C5|Am|G5|C5; C5|D5|G5|C5; G5|G5|C5|C5; C5|Am|D5|G5; Am|Am|C5|G5; C5|G5|Am|C5; Am|D5|G5|C5; D5|G5|C5|C5; C|Am|C|G5" },
    { "bagpipe", "mix", "C|C|F|C; C|Bb|C|C; C|Bb|F|C; C|C|Bb|Bb; F|C|Bb|C; C|F|Bb|C; C|C|Bb|C; C|Bb|C|F C; C|F|C|Bb; Bb|C|F|C; F|F|C|C; C|Bb|Bb|C" },
    { "renmin", "dor", "Cm|Bb|Cm|Gm|Cm|Bb|Gm|Cm; Cm|Eb|Bb|Cm; Eb|Bb|Cm|G|Eb|Bb|Cm G|C; Cm|F|Cm|G; Cm|Gm|Cm|Bb|Eb|Bb|Gm|Cm; Cm|Bb|Eb|Bb|Cm|Bb|Cm|C; Cm|G|Cm|Bb; Eb|Eb|Bb|Bb|Cm|Cm|G|Cm; Cm|Cm|Gm|Cm; Cm|Fm|Bb|Eb; Bb|Cm|Gm|Cm" },
    { "renmaj", "mix", "C|G|Am|G|F|C|G|C; C|F|C|G; C|Bb|C|G; C|G|C|F|C|G|F|C; F|C|Bb|C; C|Am|F|C|Dm|G|C|C; C|F|G|C; Am|G|F|C; C|C|G|C" },
    { "classmin", "hm", "Cm|Fm|G7|Cm|Ab|Fm|G7|Cm; Cm|G7|G7|Cm|Fm|Cm|G7|Cm; Cm|Fm|Bb7|Eb|Ab|Dm7b5|G7|Cm; Cm|Cm/Eb|Fm|G|Cm|Ab|G7|Cm; Cm|G/B|Cm|G|Ab|Eb|Fm|G; Cm|C7|Fm|Dm7b5|G7|Cm|G7|Cm; Cm|Ab|Fm|G|Cm|Fm|G7|Cm; Fm|Cm|G7|Cm|Fm|Cm|D7|G7; Cm|Dm7b5|G7|Cm|Eb|Bb7|G7|Cm; Cm|Fm6|G7|Cm|C7|Fm|G7|Cm; Cm|Eb|Ab|Fm|G|G7|Cm|Cm; Cm|D7|G|Cm|Fm|G7|Cm|G" },
    { "classmaj", "", "C|G7|C|F|C|G7|Am|G; C|F|G7|C|Am|Dm|G7|C; C|Am|Dm|G7|C|F|G7|C; C|C|G7|G7|G7|G7|C|C; C|G/B|Am|E7|F|C|D7|G7; F|C|G7|C|Dm|Am|G7|C; C|A7|Dm|G7|C|A7|Dm G7|C; C|D7|G|G|C|F|G7|C; C|E7|Am|C7|F|C|G7|C; C|C/E|F|G|Am|F|G7|C; G7|C|G7|C|F|C|G7|C; C|Dm|G|Em|F|C|G7|C; C|G|Am|Em|F|C|F|G" },
    { "impress", "lyd", "Cmaj9|D9|Cmaj9|Bm7; Cmaj7|Ebmaj7|Cmaj7|Ebmaj7; Cmaj9|Am9|D9|D9; Em9|Cmaj9|Em9|D; Cmaj7#11|Cmaj7#11|Bm7|Bm7; Cmaj9|Abmaj9|Cmaj9|Bbmaj9; Am9|Bm7|Cmaj9|D; Gmaj9|Cmaj9|Gmaj9|Cmaj9; Cmaj9|Bbmaj9|Am9|Gmaj9; Em7|Gmaj7|Cmaj9|Cmaj9; Cmaj9|D9|Ebmaj7|D9; Bm7|Cmaj9|Am9|Gmaj9" },
    { "ragtime", "", "C|C|G7|C|F|C|D7|G7; C|G7|C|C7|F|Fdim7|C|G7; F|F|C|A7|D7|G7|C|C; C|A7|D7|G7|C|A7|D7 G7|C; C|C7|F|Fm|C|A7|D7|G7; G7|C|G7|C|D7|G|D7|G7; C|C|F|C|G7|G7|C|G7; Am|E7|Am|E7|C|G7|D7|G7; C|B7|C|A7|D7|G7|C|C; F|C|G7|C|F|C|D7|G7; C|E7|A7|D7|G7|C|D7|G7; C|F|C|A7|D7|D7|G7|G7" },
    { "march", "", "C|C|G7|G7|G7|G7|C|C|F|F|C|A7|D7|G7|C|C; C|G7|C|C|F|C|D7|G7|C|G7|C|C7|F|C|G7|C; C|C|C|G7|G7|G7|G7|C|C|C7|F|Fdim7|C|G7|C|C; F|F|C|C|G7|G7|C|C7|F|F|C|A7|D7|G7|C|C; C|Am|Dm|G7|C|Am|D7|G7|C|C7|F|D7|C|G7|C|C; C|F|C|C|G7|C|D7|G7|C|F|C|C|F|C|G7|C; C|C|F|F|G7|G7|C|G7|C|C|F|A7|Dm|G7|C|C; G7|G7|C|C|G7|G7|C|C|F|F|C|A7|D7|G7|C|C; C|E7|Am|Am|F|C|D7|G7|C|E7|Am|F|C|G7|C|C; C|C|D7|D7|G7|G7|C|G7|C|C7|F|Fm|C|G7|C|C; C|G7|G7|C|F|C|G7|G7|C|G7|A7|Dm|F|G7|C|C; C|C|G7|C|Dm|Dm|G7|G7|C|C7|F|F|C|G7|C|C" },
};

// ------------------------------------------------------------------ music\styles
struct Style { str folder, genre; double lo = 100, hi = 120; Vec<const Family*> family; bool pure = false; Vec<str> titles; };   // pure: the band stays the band
static str trim(str s) { while (!s.empty() && (unsigned char)s.back() <= ' ') s.pop_back(); size_t i = 0; while (i < s.size() && (unsigned char)s[i] <= ' ') i++; return s.substr(i); }
static Vec<str> cut(const str& s, const str& d) { Vec<str> v; size_t p = 0; for (;;) { const size_t e = s.find(d, p); v.push_back(trim(s.substr(p, e == str::npos ? e : e - p))); if (e == str::npos) return v; p = e + d.size(); } }
static Vec<str> words(const str& s) { std::istringstream in(s); Vec<str> v; str w; while (in >> w) v.push_back(w); return v; }
inline Vec<Style> readStyles(const str& text, const str& folder, Vec<str>& wrong) {
    Vec<Style> all;
    for (const str& l : cut(text, "\n")) {
        if (l.empty() || l[0] == ';') continue;
        const Vec<str> p = cut(l, "|"); if (p.size() != 5) { wrong.push_back("a style needs five fields: " + l.substr(0, 40)); continue; }
        Style s; s.folder = folder; s.genre = p[0]; s.lo = atof(p[1].c_str()); s.hi = atof(p[1].substr(p[1].find('-') + 1).c_str()); s.pure = p[3] == "pure"; s.titles = cut(p[4], " / ");
        for (const str& w : words(p[2])) { const Family* f = nullptr; for (const Family& q : FAMILY) if (w == q.name) f = &q; if (f) s.family.push_back(f); else wrong.push_back(s.genre + ": no chords called " + w); }
        for (const str& t : s.titles) for (unsigned char c : t) if (c < 32 || c > 126 || strchr("\\/:*?\"<>|", c)) { wrong.push_back(s.genre + ": this title can not be a file name: " + t); break; }
        if (s.lo < 20 || s.hi < s.lo) wrong.push_back(s.genre + ": how fast?");
        if (!s.family.empty()) all.push_back(s);
    }
    return all;
}

// ------------------------------------------------------------------ a song text, taken apart
struct Note { int pos = 0, len = 1; str flag, tok; int d = 0, semi = 0; };   // d: step of the scale from 0. tok: as it was written
struct Bar { int lead = 0; Vec<Note> n; };                   // lead: so many steps at the start still belong to the note before
struct Pattern { char kind = 0; str name, inst, body; Vec<std::pair<str, str>> drums; };
struct Part { int bars = 0; str chords; Vec<str> pats, flags; int up = 0; };
struct Band { str name, opts; int prog = 0; };
struct Source {
    str folder, genre, title, mode, opts; double bpm = 120; int beat = 4, per = 16, swing = -1; str swingName; bool noEnd = false; int steps = 7;
    Vec<Band> inst; Vec<str> chords; Vec<Pattern> pats; Vec<Part> parts;
    const Pattern* find(const str& n) const { for (auto& p : pats) if (p.name == n) return &p; return nullptr; }
};
static Vec<Bar> toBars(const str& body, int per) {
    Vec<Bar> v; Vec<std::pair<str, char>> t; str pre;
    for (char c : SongText::unfold(body)) {
        if (strchr("^_~><+=", c)) { pre += c; continue; }
        if (c == '*') { do t.push_back({ "", '-' }); while (t.size() % (size_t)per); pre.clear(); continue; }
        t.push_back({ pre, c }); pre.clear();
    }
    v.resize((t.size() + per - 1) / per);
    for (size_t i = 0; i < t.size(); i++) {
        Bar& b = v[i / per]; const int p = (int)(i % per); const char c = t[i].second; if (c == '.') continue;
        if (c == '-') { if (b.n.empty()) { if (b.lead == p) b.lead++; } else if (b.n.back().pos + b.n.back().len == p) b.n.back().len++; continue; }
        Note n; n.pos = p; n.tok = t[i].first + c; for (char q : t[i].first) if (strchr("^_~", q)) n.flag += q; n.d = c >= '1' && c <= '9' ? c - '1' : c >= 'a' && c <= 'g' ? c - 'a' + 9 : 0; b.n.push_back(n);
    }
    return v;
}
template <class F> static str toText(const Vec<Bar>& v, int per, F tok) {
    str o; for (size_t k = 0; k < v.size(); k++) { Vec<str> s((size_t)per, "."); for (int i = 0; i < std::min(per, v[k].lead); i++) s[i] = "-"; for (const Note& n : v[k].n) { if (n.pos >= per) continue; s[n.pos] = tok(n); for (int i = 1; i < n.len && n.pos + i < per; i++) s[n.pos + i] = "-"; } if (k) o += " | "; for (auto& x : s) o += x; }
    return o;
}
inline Vec<Source> readSources(const str& text) {
    Vec<Source> all;
    for (const str& l : cut(text, "\n")) {
        if (l.empty() || l[0] == ';') continue;
        if (l[0] == '#') { const Vec<str> h = cut(l.substr(1), "|"); all.emplace_back(); if (h.size() == 3) { all.back().folder = h[0]; all.back().genre = h[1]; all.back().title = h[2]; } continue; }
        if (all.empty()) continue;
        Source& s = all.back(); const Vec<str> w = words(l); const char c = l[0]; size_t at = 0; for (int k = 0; k < (c == 'd' ? 2 : c == '+' ? 1 : 3); k++) { while (at < l.size() && l[at] == ' ') at++; while (at < l.size() && l[at] != ' ') at++; }
        if (c == '@') {
            s.bpm = atof(w[1].c_str()); size_t i = 1; while (i < w[2].size() && (w[2][i] == '#' || w[2][i] == 'b')) i++; s.mode = w[2].substr(i);
            for (size_t k = 3; k < w.size(); k++) { const size_t e = w[k].find('='); const str n = w[k].substr(0, e); const int v = e == str::npos ? 0 : atoi(w[k].c_str() + e + 1); if (n == "sw" || n == "sw8") { s.swing = v; s.swingName = n; continue; } if (n == "beat") { s.beat = v; s.per = v * 4; } if (n == "bar") s.per = v; if (n == "noend") s.noEnd = true; s.opts += " " + w[k]; }
            const auto f = SongText::modes().find(s.mode); if (f != SongText::modes().end()) s.steps = (int)f->second.size();
        }
        if (c == 'i') { Band b; b.name = w[1]; b.prog = atoi(w[2].c_str()); for (size_t k = 3; k < w.size(); k++) b.opts += " " + w[k]; s.inst.push_back(b); }
        if (c == 'c') s.chords.push_back(w[1]);
        if (strchr("bham", c)) { Pattern p; p.kind = c; p.name = w[1]; p.inst = w[2]; p.body = l.substr(at); s.pats.push_back(p); }
        if (c == 'd' || c == '+') { if (c == 'd') { Pattern p; p.kind = c; p.name = w[1]; s.pats.push_back(p); } for (const str& q : words(l.substr(at))) { const size_t e = q.find('='); if (e != str::npos && !s.pats.empty()) s.pats.back().drums.push_back({ q.substr(0, e), SongText::unfold(q.substr(e + 1)) }); } }
        if (c == 's') { Part p; p.bars = atoi(w[1].c_str()); p.chords = w[2]; for (size_t k = 3; k < w.size(); k++) { if (s.find(w[k])) p.pats.push_back(w[k]); else if ((w[k][0] == '+' || w[k][0] == '-') && w[k].size() > 1) p.up = atoi(w[k].c_str()); else p.flags.push_back(w[k]); } s.parts.push_back(p); }
    }
    return all;
}

// ------------------------------------------------------------------ the composer
struct Pool { std::map<str, Vec<std::pair<int, Bar>>> tunes, hits; };   // rhythms of all songs in a folder: steps in a bar, and the bar
inline Pool makePool(const Vec<Source>& all) { Pool p; for (const Source& s : all) for (const Pattern& q : s.pats) if (q.kind == 'm' || q.kind == 'h') for (const Bar& b : toBars(q.body, s.per)) if (!b.n.empty() && !b.lead) (q.kind == 'm' ? p.tunes : p.hits)[s.folder].push_back({ s.per * 100 + s.beat, b }); return p; }

class Composer {
    const Source& src; const Style& st; const Pool& pool; Dice r; int key = 0, N = 7, per = 16, beat = 4; Vec<int> scale;
    struct Chord { int root = 0; Vec<int> iv; }; struct Prog { str text; Vec<Vec<Chord>> bar; }; Prog prog[2];
    struct Tune { Vec<Bar> bar; Vec<int> like; };            // like: the bar this one repeats, or -1
    std::map<str, str> same; std::map<str, Tune> tunes; std::map<str, std::pair<str, str>> drumSame;

    static str keyName(int k) { static const char* const N_[] = { "C", "Db", "D", "Eb", "E", "F", "F#", "G", "Ab", "A", "Bb", "B" }; return N_[(k % 12 + 12) % 12]; }
    str moved(const str& w) const {                          // a chord in C, in the key of this song
        auto root = [&](const str& s, size_t& i) { static const int V[] = { 9, 11, 0, 2, 4, 5, 7 }; int n = V[s[0] - 'A']; i = 1; while (i < s.size() && (s[i] == '#' || s[i] == 'b')) n += s[i++] == '#' ? 1 : -1; return keyName(n + key); };
        const size_t sl = w.find('/'); const str a = w.substr(0, sl); size_t i = 0; str o = root(a, i); o += a.substr(i); if (sl != str::npos) { size_t k = 0; o += "/" + root(w.substr(sl + 1), k); } return o;
    }
    Prog readProg(const str& t) const { Prog p; for (const str& b : cut(t, "|")) { p.bar.emplace_back(); if (!p.text.empty()) p.text += " | "; bool first = true; for (const str& w : words(b)) { const str m = moved(w); Chord c; SongText::Chord q; if (SongText::chord(m, q)) { c.root = q.root; c.iv = q.iv; } p.bar.back().push_back(c); p.text += (first ? "" : " ") + m; first = false; } } return p; }
    const Chord& chordAt(const Prog& p, int bar, int pos) const { const auto& b = p.bar[(size_t)bar % p.bar.size()]; return b[std::min(b.size() - 1, (size_t)pos * b.size() / (size_t)per)]; }
    int pc(int d) const { return (key + scale[(size_t)((d % N + N) % N)]) % 12; }
    static bool in(const Chord& c, int p) { for (int x : c.iv) if ((c.root + x) % 12 == (p + 12) % 12) return true; return false; }
    // how badly a tone sits on a chord: 0 it belongs to it, 1 it is a color, 2 it is just below one of its tones, 3 just above
    static int rub(const Chord& c, int p) { if (in(c, p)) return 0; if (in(c, p + 11)) return 3; if (in(c, p + 1)) return 2; return 1; }

    // ---- rhythm
    int grid(const Bar& b) const { for (int g : { beat, beat / 2, 1 }) if (g > 0) { bool ok = true; for (auto& n : b.n) ok = ok && n.pos % g == 0; if (ok) return g; } return 1; }
    static void tidy(Bar& b, int per) { std::stable_sort(b.n.begin(), b.n.end(), [](const Note& a, const Note& c) { return a.pos < c.pos; }); for (size_t i = 0; i < b.n.size(); i++) { if (i && b.n[i].pos == b.n[i - 1].pos) { b.n.erase(b.n.begin() + i); i--; continue; } const int stop = i + 1 < b.n.size() ? b.n[i + 1].pos : per; b.n[i].len = std::max(1, std::min(b.n[i].len, stop - b.n[i].pos)); } if (!b.n.empty()) b.lead = std::min(b.lead, b.n[0].pos); }
    Bar bent(Bar b, int times, bool keepFirst) {
        while (times-- > 0 && !b.n.empty()) {
            int g = grid(b); if (g == beat) g = std::max(1, beat / 2); const int k = r.i((int)b.n.size()), what = r.i(5); Note& n = b.n[k]; const bool tied = k > 0 && b.n[k - 1].pos + b.n[k - 1].len == n.pos;
            if (what == 0 || what == 1) {                    // a little earlier or later
                if (!n.pos && (keepFirst || r.p(.8))) continue;
                const int to = n.pos + (r.p(.5) ? g : -g); if (to < 0 || to >= per) continue; bool taken = false; for (auto& q : b.n) taken = taken || (&q != &n && q.pos == to); if (taken) continue;
                const int end = n.pos + n.len; n.pos = to; n.len = std::max(1, end - to); if (tied) b.n[k - 1].len = std::max(1, to - b.n[k - 1].pos);
            } else if (what == 2) { if (n.len < 2 * g) continue; Note q = n; const int half = std::max(g, n.len / 2 / g * g); q.pos += half; q.len = n.len - half; q.flag.clear(); n.len = half; b.n.push_back(q); }
            else if (what == 3) { if (k == 0 || b.n.size() < 3) continue; if (tied) b.n[k - 1].len += n.len; b.n.erase(b.n.begin() + k); }
            else { if (keepFirst || b.lead || per % 2) continue; const int h = per / 2; for (auto& q : b.n) { if (q.pos < h) q.len = std::min(q.len, h - q.pos); q.pos = (q.pos + h) % per; } }
            tidy(b, per);
        }
        tidy(b, per); return b;
    }
    static double held(const Bar& b) { int s = 0; for (auto& n : b.n) s += n.len; return b.n.empty() ? 0 : s / (double)b.n.size(); }
    // a bar of somebody else's song in the same folder that moves about as fast
    bool borrow(const std::map<str, Vec<std::pair<int, Bar>>>& from, const Bar& like, Bar& out) { const auto f = from.find(src.folder); if (f == from.end()) return false; for (int k = 0; k < 40; k++) { const auto& q = r.of(f->second); if (q.first != per * 100 + beat || std::abs((int)q.second.n.size() - (int)like.n.size()) > 2 || std::fabs(held(q.second) - held(like)) > 1.6) continue; out = q.second; str fl; for (auto& n : like.n) if (!n.flag.empty() && r.p(.5)) fl = n.flag; for (auto& n : out.n) n.flag = r.p(.3) ? fl : ""; return true; } return false; }

    // ---- tunes
    Tune rhythm(const Vec<Bar>& seed, int bars) {
        Vec<Bar> full; int rests = 0; for (auto& b : seed) { if (b.n.empty()) rests++; else full.push_back(b); } Tune t; if (full.empty()) { t.bar = seed; t.like.assign(seed.size(), -1); return t; }
        const bool talk = rests * 4 >= (int)seed.size() && rests > 0; auto fresh = [&](double other) { Bar b = r.of(full), q; if (!st.pure && r.p(other) && borrow(pool.tunes, b, q)) b = q; b.lead = 0; return bent(b, 1 + r.i(3), false); };
        const Bar parts[5] = { fresh(.35), fresh(.5), fresh(.3), fresh(.5), fresh(.2) }; static const char* const FORM[] = { "ABAC", "AABC", "AABA", "ABAB", "ABAC", "ABCB", "AAAB", "ABCD" };
        str form; while ((int)form.size() < bars) { str f = FORM[r.i(8)]; if (form.size() >= 4 && r.p(.35)) for (char& c : f) c = c == 'A' ? 'C' : c == 'C' ? 'E' : c; form += f; } form.resize((size_t)bars);
        for (int i = 0; i < bars; i++) {
            Bar b = parts[form[i] - 'A']; int like = -1; if (talk && seed[(size_t)i % seed.size()].n.empty()) { t.bar.emplace_back(); t.like.push_back(-1); continue; }
            for (int k = 0; k < i && like < 0; k++) if (form[k] == form[i] && !t.bar[k].n.empty()) like = k;
            if ((i % 4 == 3 || i == bars - 1) && b.n.size() > 2 && r.p(i == bars - 1 ? .75 : .35)) { const size_t keep = std::max<size_t>(1, b.n.size() * 3 / 5); const bool legato = held(b) > 1.4; b.n.resize(keep); b.n.back().len = legato ? per - b.n.back().pos : b.n.back().len; tidy(b, per); like = -1; }   // the end of a line breathes
            t.bar.push_back(b); t.like.push_back(like);
        }
        return t;
    }
    struct Range { double lo = 0, hi = 7, again = .2; int kinds = 3; };
    Range rangeOf(const Vec<Bar>& seed) const {
        Range q; q.lo = 99; q.hi = -99; std::set<int> k; int last = -99, same_ = 0, all = 0; double f = N / (double)src.steps;
        for (auto& b : seed) for (auto& n : b.n) { int d = n.d; for (char c : n.tok) d += c == '>' ? src.steps : c == '<' ? -src.steps : 0; q.lo = std::min(q.lo, d * f); q.hi = std::max(q.hi, d * f); k.insert(d); if (last != -99) { all++; same_ += last == d; } last = d; }
        q.kinds = (int)k.size(); q.again = all ? same_ / (double)all : 0; if (q.kinds > 1 && q.hi - q.lo < 4) q.hi = q.lo + 4; return q;
    }
    // the tone of the scale at step d, bent by half a tone when the chord wants its neighbor and the scale does not have that one
    void place(Note& n, const Chord& c, int d) const { n.d = d; n.semi = 0; const int p = pc(d); if (in(c, p)) return; for (int s : { 1, -1 }) { const int q = (p + s + 12) % 12; if (!in(c, q)) continue; bool has = false; for (int k = 0; k < N; k++) has = has || pc(k) == q; if (!has) { n.semi = s; return; } } }
    // seven notes out of ten decide themselves by this: near the last one, on the chord where it counts, along a line, like the bar it answers
    double sing(Tune& t, const Prog& p, const Range& q, const Tune* lead, double apart) {
        double cost = 0; const int lo = (int)std::floor(q.lo) - 1, hi = (int)std::ceil(q.hi) + 1; const int bars = (int)t.bar.size(); double phase = r.f() * 6.283, tilt = (r.f() - .5) * 1.4; const double mid = (q.lo + q.hi) / 2, amp = std::max(1., (q.hi - q.lo) / 2);
        int was = (int)std::lround(mid + (r.f() - .5) * amp), step = 0, rocks = 0; bool any = false;   // rocks: how often it has gone to and fro between two notes
 std::set<int> kinds; int lastBar = -1; for (int i = 0; i < bars; i++) if (!t.bar[i].n.empty()) lastBar = i;
        for (int i = 0; i < bars; i++) for (size_t k = 0; k < t.bar[i].n.size(); k++) {
            Note& n = t.bar[i].n[k]; const Chord& c = chordAt(p, i, n.pos); const bool strong = n.pos % (beat * 2) == 0 || n.len >= beat, end = i == lastBar && k + 1 == t.bar[i].n.size();
            const double x = (i + n.pos / (double)per) / std::max(1, bars); double aim = mid + amp * .8 * std::sin(phase + x * 6.283 * (bars > 4 ? 2 : 1)) + tilt * amp * (x - .5), pull = .34;
            if (t.like[i] >= 0 && k < t.bar[t.like[i]].n.size()) { aim = t.bar[t.like[i]].n[k].d; pull = 1.15; }
            int master = 99; if (lead && i < (int)lead->bar.size() && k < lead->bar[i].n.size()) { master = lead->bar[i].n[k].d; aim = master + apart; pull = 1.4; }
            double best = 1e9; Note pick = n;
            for (int d = lo; d <= hi; d++) {
                Note m = n; place(m, c, d); const int u = rub(c, (pc(d) + m.semi + 12) % 12), jump = std::abs(d - was); static const double S[] = { 0, 1.1, 4, 7 }, W[] = { 0, .4, 1.3, 2 };
                double e = (strong ? S : W)[u] + std::fabs(d - aim) * pull + r.f() * .9 + (m.semi ? .3 : 0); if (n.len >= beat * 2 && u > 1) e += 5;
                if (any && !lead) { static const double J[] = { 0, .15, .5, 1.1, 1.6, 2.4, 3, 3.2 }; e += jump == 0 ? (r.p(q.again) ? -.4 : 1.5) : jump < 8 ? J[jump] : 6; if (std::abs(step) >= 4 && (d - was) * step > 0) e += 1.6; if (step && d == was - step) e += .5 + .5 * rocks; }
                if (d == master) e += 4; if (end && !lead) { const int root = p.bar[0][0].root, tone = (pc(d) + m.semi + 12) % 12; e += tone == root ? 0 : u == 0 ? .5 : 3; } if (d < q.lo || d > q.hi) e += 1;
                if (e < best) { best = e; pick = m; }
            }
            cost += best; n = pick; rocks = any && step && n.d == was - step ? rocks + 1 : 0; step = any ? n.d - was : 0; was = n.d; any = true; kinds.insert(n.d);
        }
        if ((int)kinds.size() < std::min(3, q.kinds)) cost += 40; return cost;
    }
    str tuneText(const Tune& t) const {
        return toText(t.bar, per, [&](const Note& n) { str o = n.flag; int d = n.d; while (d < 0) { o += '<'; d += N; } while (d > 15) { o += '>'; d -= N; } if (n.semi) o += n.semi > 0 ? '+' : '='; return o + (char)(d < 9 ? '1' + d : 'a' + d - 9); });
    }
    static str shapeOf(const Vec<Bar>& b, int per) { return toText(b, per, [](const Note&) { return str("n"); }); }
    str tune(const Pattern& q, int which) {
        const Prog& p = prog[which]; const str id = q.body + (which ? "B" : "A"); const auto had = same.find(id); if (had != same.end()) return had->second;
        const Vec<Bar> seed = toBars(q.body, per); const Range w = rangeOf(seed); const int L = (int)p.bar.size(), bars = L < 3 ? 4 : L;
        if (w.kinds <= 1) { Tune t; for (auto& b : seed) t.bar.push_back(b.n.empty() ? b : bent(b, r.i(3), true)); return same[id] = toText(t.bar, per, [](const Note& n) { return n.tok; }); }   // one tone: a machine, not a tune
        // somebody who plays the same rhythm at the same time is the second voice
        for (const Pattern& o : src.pats) {
            if (o.kind != 'm' || o.body == q.body || &o >= &q) continue; const auto f = tunes.find(o.body + (which ? "B" : "A")); if (f == tunes.end() || shapeOf(toBars(o.body, per), per) != shapeOf(seed, per)) continue;
            bool together = false; for (auto& a : src.parts) together = together || (std::count(a.pats.begin(), a.pats.end(), o.name) && std::count(a.pats.begin(), a.pats.end(), q.name)); if (!together) continue;
            const Range v = rangeOf(toBars(o.body, per)); double apart = (w.lo + w.hi - v.lo - v.hi) / 2; if (std::fabs(apart) < 2) apart = apart < 0 ? -2 : 2; Tune t = f->second; for (auto& l : t.like) l = -1; Range wide = w; wide.lo = std::min(w.lo, v.lo + apart) - 2; wide.hi = std::max(w.hi, v.hi + apart) + 2; sing(t, p, wide, &f->second, apart); tunes[id] = t; return same[id] = tuneText(t);
        }
        Tune best; double low = 1e9; const auto other = tunes.find(q.body + (which ? "A" : "B")); Tune t = other != tunes.end() && (int)other->second.bar.size() == bars && r.p(.55) ? other->second : rhythm(seed, bars);
        for (int k = 0; k < 24; k++) { Tune c = t; const double e = sing(c, p, w, nullptr, 0); if (e < low) { low = e; best = c; } }
        tunes[id] = best; return same[id] = tuneText(best);
    }

    // ---- bass, chords, arpeggios
    static bool regular(const Vec<Bar>& v, int step, int per) { for (auto& b : v) { const str s = toText({ b }, per, [](const Note&) { return str("n"); }); for (int i = 0; i + step < per; i++) if (s[i] != s[i + step]) return false; } return true; }
    str bass(const Pattern& q, int prog_) {
        const auto had = same.find("b" + q.body); if (had != same.end()) return had->second; Vec<Bar> v = toBars(q.body, per); if (v.empty() || (prog_ >= 115 && prog_ <= 118)) return q.body;
        Vec<str> bag; std::set<str> kinds; for (auto& b : v) for (auto& n : b.n) { bag.push_back(n.tok); kinds.insert(n.tok); } const bool steady = regular(v, beat, per), plain = kinds.size() < 2; const double loose = st.pure ? .3 : .6;
        auto again = [&](const Bar& b) {
            Bar o = steady || !r.p(loose + .2) ? b : bent(b, 1 + r.i(2), true);
            for (size_t i = 1; i < o.n.size(); i++) if (!plain && r.p(.45)) { const str t = r.of(bag); o.n[i].tok = t; } if (plain && o.n.size() > 2 && r.p(.5)) o.n.back().tok = r.of(Vec<str>{ "5", "8", "7", "8" });
            if (plain && o.n.size() > 5 && r.p(.3)) o.n[o.n.size() / 2].tok = "8"; return o;
        };
        Vec<Bar> o; for (auto& b : v) o.push_back(again(b)); if (o.size() == 1 && r.p(.5)) { Bar e = o[0]; for (size_t i = e.n.size() / 2; i < e.n.size(); i++) if (i && r.p(.6)) e.n[i].tok = plain ? r.of(Vec<str>{ "1", "5", "8" }) : r.of(bag); o.push_back(e); }
        return same["b" + q.body] = toText(o, per, [](const Note& n) { return n.tok; });
    }
    str hits(const Pattern& q) {
        const auto had = same.find("h" + q.body); if (had != same.end()) return had->second; Vec<Bar> v = toBars(q.body, per); bool moves = false; for (auto& b : v) moves = moves || b.n.size() > 1;
        if (!moves || regular(v, per / 2, per)) return q.body;   // the skank of a reggae guitar is what makes it one
        for (auto& b : v) { if (b.n.empty() || r.p(st.pure ? .6 : .25)) continue; Bar o; if (!st.pure && r.p(.35) && borrow(pool.hits, b, o)) b = o; b = bent(b, 1 + r.i(2), true); }
        return same["h" + q.body] = toText(v, per, [](const Note& n) { const char c = n.tok.back(); return str(1, strchr("xXo", c) ? c : 'x'); });
    }
    str arp(const Pattern& q) {
        const auto had = same.find("a" + q.body); if (had != same.end()) return had->second; Vec<Bar> v = toBars(q.body, per); std::set<int> s; size_t most = 0; for (auto& b : v) { most = std::max(most, b.n.size()); for (auto& n : b.n) s.insert(n.d + 1); }
        Vec<int> d(s.begin(), s.end()); if (d.size() < 2) d = { 1, 2, 3, 4 }; if (d.size() == 2) d.push_back(d[1] + 1); const int k = (int)d.size(), len = most >= 12 && r.p(.6) ? 8 : r.p(.5) ? 4 : 8; Vec<int> w; const int shape = r.i(6), rot = r.i(4);
        for (int i = 0; i < len; i++) { const int j = (i + rot) % len; int a = 0; if (shape == 0) a = j % k; if (shape == 1) a = k - 1 - j % k; if (shape == 2) { const int m = std::max(1, 2 * k - 2); a = j % m; if (a >= k) a = m - a; } if (shape == 3) a = j % 2 ? 1 + (j / 2) % (k - 1) : 0; if (shape == 4) a = j % 4 == 0 ? 0 : j % 4 == 2 ? k / 2 : k - 1; if (shape == 5) a = r.i(k); w.push_back(d[a]); }
        if (std::set<int>(w.begin(), w.end()).size() < 2) w = d;
        if (!st.pure && r.p(.3)) for (auto& b : v) if (!b.n.empty()) b = bent(b, 1, true);
        size_t at = 0; for (auto& b : v) { for (auto& n : b.n) n.d = w[at++ % w.size()]; } return same["a" + q.body] = toText(v, per, [](const Note& n) { return std::to_string(n.d); });
    }

    // ---- drums
    static bool any(const str& k, const char* of) { return (" " + str(of) + " ").find(" " + k + " ") != str::npos; }
    std::pair<str, str> drum(const str& k, const str& s, const str& back) {   // back: where the snare is
        const auto had = drumSame.find(k + s); if (had != drumSame.end()) return had->second; str o = s, name = k; const int L = (int)s.size(); auto on = [&](int i) { return o[i] != '.' && o[i] != '-'; }; int count = 0; for (int i = 0; i < L; i++) count += on(i); auto snare = [&](int i) { return !back.empty() && back[(size_t)i % back.size()] != '.'; };
        const bool world = src.folder == "World" || st.pure;
        if (any(k, "kk kd ft")) {
            bool four = true; for (int i = 0; i < L; i += beat) four = four && on(i);
            if (!four && count < L * 3 / 4) for (int t = r.i(3); t > 0; t--) {
                const int what = r.i(3); Vec<int> hit, free_; for (int i = 1; i < L; i++) (on(i) ? hit : free_).push_back(i);
                if (what == 0 && hit.size() > 1) o[r.of(hit)] = '.'; if (what == 1 && !free_.empty()) { const int i = r.of(free_); if (!snare(i) && (i % 2 == 0 || on((i + 1) % L) || r.p(.3))) o[i] = 'x'; }
                if (what == 2 && !hit.empty()) { const int i = r.of(hit), j = i + (r.p(.5) ? 1 : -1); if (j > 0 && j < L && !on(j) && !snare(j)) std::swap(o[i], o[j]); }
            }
        } else if (any(k, "sn se cl rm")) {
            for (int i = 1; i + 1 < L; i++) if (strchr("o,", o[i]) && r.p(.35)) { const int j = i + (r.p(.5) ? 1 : -1); if (!on(j)) std::swap(o[i], o[j]); }
            if (k == "sn" && count <= L / 8 && !world && r.p(.3)) { const int i = r.of(Vec<int>{ 7, 9, 15 }); if (i < L && !on(i)) o[i] = 'o'; } if (k == "sn" && !world && r.p(.15)) name = "se";
        } else if (any(k, "hh oh rd hp ch cr")) {
            if (L == 16 && per == 16 && beat == 4 && !world && r.p(.55)) {
                static const char* const FULL[] = { "xoxoxoxoxoxoxoxo", "xxxxxxxxxxxxxxxx", "x.xxx.xxx.xxx.xx", "xoxxxoxxxoxxxoxx", "xoXoxoXoxoXoxoXo" }, *const HALF[] = { "x.x.x.x.x.x.x.x.", "x.xxx.x.x.xxx.x.", "x.o.x.o.x.o.x.o.", "x.x.x.x.x.x.xxx.", "X.x.X.x.X.x.X.x." };
                if (k == "hh" && s.find_first_of("2345678") != str::npos) { for (int i = 0; i < L; i++) if (o[i] >= '2' && o[i] <= '8') { const char c = o[i]; const int j = r.i(L); o[i] = 'x'; o[j] = c; } } else if (count >= 12 && k != "cr") o = FULL[r.i(5)]; else if (count == 8 && s[0] != '.') o = k == "cr" || k == "oh" ? o : HALF[r.i(5)];
            }
        } else {
            const bool same_ = L % 8 == 0 && [&] { for (int i = 0; i + 4 < L; i++) if (s[i] != s[i + 4]) return false; return true; }();
            if (!same_ && L == 16 && r.p(world ? .25 : .5)) { const int by = r.of(Vec<int>{ 4, 8, 12, 2 }); o = s.substr(by) + s.substr(0, by); }
            if (!world && r.p(.3)) for (const char* g : { "cb cv wb ag", "co cg bh", "sh ma cu jb", "ti tl cs", "lt mt ht" }) if (any(k, g)) { name = r.of(words(g)); break; }
        }
        return drumSame[k + s] = { name, o };
    }

    // ---- who plays, and in which order
    int otherSound(int p) {
        static const Vec<Vec<int>> G = { { 80, 81, 82, 84, 87, 90, 62 }, { 53, 54, 85, 91 }, { 88, 89, 94, 95, 50 }, { 48, 49, 50, 51 }, { 4, 5 }, { 0, 1 }, { 33, 34, 35 }, { 36, 37, 34 }, { 38, 39 }, { 11, 12, 98, 9, 14, 10, 108 }, { 65, 66, 67, 64 }, { 56, 59, 57, 60 }, { 61, 62, 63 }, { 24, 25 }, { 26, 27, 28 }, { 29, 30 }, { 73, 71, 68, 75, 74, 72 }, { 16, 17, 18 }, { 52, 91, 54 }, { 45, 46, 107, 106 } };
        if (!r.p(st.pure ? .12 : .48)) return p; for (auto& g : G) if (std::count(g.begin(), g.end(), p)) return r.of(g); return p;
    }
    int fit(int bars, int which) const { const int L = (int)prog[which].bar.size(); if (L <= 4) return std::max(2, bars); if (L == 8 && bars <= 4) return 4; return std::max(L, (bars + L / 2) / L * L); }
public:
    Composer(const Source& s, const Style& y, const Pool& p, const str& title, int attempt) : src(s), st(y), pool(p), r(y.genre + "|" + title + "|" + std::to_string(attempt)), per(s.per), beat(s.beat) {}
    // nth: 1 for the second song of the genre. The songs of a genre share neither key nor chords
    str write(const str& title, int nth, int attempt) {
        const Family& fam = *st.family[(size_t)nth % st.family.size()]; scale = SongText::modes().at(fam.mode); N = (int)scale.size(); int turn = 0; for (int k = 1; k < nth; k++) turn += st.family[(size_t)k % st.family.size()] == &fam;
        Dice all(st.genre + " keys"); Vec<int> keys; for (int k = 0; k < 12; k++) keys.push_back(k); all.mix(keys); key = (keys[(size_t)nth % 12] + attempt / 6 * 5) % 12;
        Vec<str> progs = cut(fam.all, ";"); Dice deal(st.genre + fam.name); deal.mix(progs); const size_t np = progs.size(); prog[0] = readProg(progs[(size_t)turn % np]); prog[1] = readProg(progs[(np - 1 - (size_t)turn % np + (np > 2 * (size_t)turn + 1 ? 0 : 1)) % np]);
        Vec<double> place_; for (int k = 0; k < 11; k++) place_.push_back(k / 10.); Dice speed(st.genre + " speed"); speed.mix(place_); const double bpm = std::round(st.lo + (st.hi - st.lo) * place_[(size_t)(nth - 1) % 11]);

        // the order of the parts
        Vec<Part> parts = src.parts; for (auto& p : parts) p.chords = p.chords == src.chords[0] ? "A" : "B"; auto has = [&](const Part& p, const char* kinds) { for (auto& n : p.pats) if (strchr(kinds, src.find(n)->kind)) return true; return false; };
        const bool lone = src.chords.size() < 2; if (lone && prog[0].bar.size() <= 8 && r.p(st.family[0] == &fam ? .5 : .35) && parts.size() > 3) for (size_t i = 2; i + 1 < parts.size(); i++) if (r.p(.5)) { parts[i].chords = "B"; break; }
        for (int t = 1 + r.i(3); t > 0; t--) {
            const int what = r.i(6), n = (int)parts.size(), k = 1 + r.i(std::max(1, n - 2)); if (n < 3) break;
            if (what == 0 && k + 1 < n - 1) std::swap(parts[k], parts[k + 1]);
            if (what == 1) { Part p = parts[k]; if (p.pats.size() > 2) p.pats.erase(p.pats.begin() + r.i((int)p.pats.size())); parts.insert(parts.begin() + k + 1, p); }
            if (what == 2 && n > 3) { Part p = parts[n - 2]; Vec<str> keep; for (auto& q : p.pats) if (!strchr("db", src.find(q)->kind)) keep.push_back(q); if (!keep.empty()) { p.pats = keep; p.bars = 4; p.flags.clear(); parts.insert(parts.end() - 1, p); auto& f = parts.back().flags; if (has(parts.back(), "d") && !std::count(f.begin(), f.end(), "crash")) f.push_back("crash"); } }
            if (what == 3) { Part& p = parts[0]; if (p.pats.size() > 1) p.pats.erase(p.pats.begin() + r.i((int)p.pats.size())); else { const Part& m = parts[(size_t)n / 2]; const str a = r.of(m.pats); if (!std::count(p.pats.begin(), p.pats.end(), a)) p.pats.push_back(a); } }
            if (what == 4) { Part p; p = parts[0]; Vec<str> l; for (auto& q : src.pats) if (q.kind != 'd' && q.kind != 'b') l.push_back(q.name); if (!l.empty()) { p.pats = { r.of(l) }; const str b = r.of(l); if (b != p.pats[0]) p.pats.push_back(b); p.bars = 4; p.flags.clear(); parts[0] = p; } }
            if (what == 5) { Part& p = parts[k]; for (auto& q : src.pats) if (q.kind != 'd' && q.kind != 'b' && !std::count(p.pats.begin(), p.pats.end(), q.name) && r.p(.4)) { p.pats.push_back(q.name); break; } }
        }
        { bool fades = false; for (auto& f : parts.back().flags) fades = fades || f == "fade"; auto& f = parts.back().flags; for (size_t i = 0; i + 1 < parts.size(); i++) { auto& g = parts[i].flags; g.erase(std::remove(g.begin(), g.end(), "fade"), g.end()); } if (fades && r.p(.4)) f.erase(std::remove(f.begin(), f.end(), "fade"), f.end()); if (!fades && !st.pure && r.p(.18)) f.push_back("fade"); }
        if ((src.folder == "Pop" || src.folder == "Hard") && parts.size() > 3) { for (auto& p : parts) p.up = 0; if (r.p(.3)) parts.back().up = 1 + r.i(2); }

        // one more player who is not in the first song
        Vec<Band> band = src.inst; for (auto& b : band) b.prog = otherSound(b.prog); str extra; const bool drums = std::any_of(src.pats.begin(), src.pats.end(), [](const Pattern& p) { return p.kind == 'd'; });
        if (!st.pure && band.size() < 13 && r.p(.65)) {
            static const std::map<str, Vec<int>> WHO = { { "Dance", { 11, 14, 98, 81, 62, 108, 46 } }, { "Hard", { 14, 98, 81, 90, 10 } }, { "Hip Hop", { 11, 73, 46, 14, 61, 107, 104 } }, { "Internet", { 98, 11, 9, 46, 88, 108, 79 } }, { "Jungle and Bass", { 11, 98, 4, 73, 14 } }, { "Pop", { 11, 9, 48, 98, 45, 61 } }, { "Rock", { 18, 48, 11, 25, 9 } }, { "Soul and Jazz", { 11, 73, 48, 4, 26, 71 } }, { "World", { 73, 21, 12, 24, 61, 11 } } };
            const auto w = WHO.find(src.folder); const int prog_ = w == WHO.end() ? 11 : r.of(w->second); const int role = r.i(3); bool pad = false; for (auto& p : src.pats) pad = pad || (p.kind == 'h' && toBars(p.body, per)[0].n.size() == 1 && toBars(p.body, per)[0].n[0].len > per / 2);
            Band g; g.name = "guest"; g.prog = prog_; g.opts = " v64 p" + std::to_string(r.p(.5) ? 36 : 92) + " o1 g70 e3"; Pattern q; q.name = "guest1"; q.inst = "guest";
            if (role == 0 && !pad) { g.prog = r.of(Vec<int>{ 89, 88, 48, 50, 95 }); g.opts = " v56"; q.kind = 'h'; q.body = "x*"; }
            else if (role == 1) { q.kind = 'a'; q.body = r.of(Vec<str>{ "1.3.5.3.", "1.2.3.4.5.4.3.2.", "5.3.2.1.", "1..3..5.", "8.5.3.5." }); while ((int)q.body.size() < per) q.body += q.body; q.body.resize((size_t)per); q.body = arp(q); }
            else { q.kind = 'm'; Bar like; Note n; n.len = 2; for (int p : { 8, 10, 12 }) { n.pos = p * per / 16; like.n.push_back(n); } Bar b; if (!borrow(pool.tunes, like, b)) b = like; Tune t; const int L = (int)prog[0].bar.size(), bars = L < 3 ? 4 : L; for (int i = 0; i < bars; i++) { t.bar.push_back(i % 2 ? b : Bar()); t.like.push_back(i > 1 && i % 2 ? 1 : -1); } Range w2; w2.lo = 4; w2.hi = 11; Tune best; double low = 1e9; for (int k = 0; k < 12; k++) { Tune c = t; const double e = sing(c, prog[0], w2, nullptr, 0); if (e < low) { low = e; best = c; } } q.body = tuneText(best); }
            band.push_back(g); extra = str(1, q.kind) + " guest1 guest " + q.body + "\n"; int in_ = 0; for (size_t i = parts.size() / 3; i < parts.size(); i++) if ((q.kind != 'm' || parts[i].chords == "A") && (r.p(.7) || !in_)) { parts[i].pats.push_back("guest1"); in_++; } if (!in_) { band.pop_back(); extra.clear(); }
        }

        // as long as a song: a minute and a quarter to two and a half
        const double sec = per / (double)beat * 60 / bpm, want = 74 + r.f() * r.f() * 80; for (auto& p : parts) p.bars = fit(p.bars, p.chords == "B"); auto length = [&] { int b = 0; for (auto& p : parts) b += p.bars; return b * sec; };
        for (int t = 0; t < 40 && length() < want * .88; t++) { const int k = 1 + r.i(std::max(1, (int)parts.size() - 1)); if (k >= (int)parts.size()) break; Part& p = parts[k]; if (p.bars <= 8) p.bars = fit(p.bars * 2, p.chords == "B"); else { Part q = p; q.flags.erase(std::remove(q.flags.begin(), q.flags.end(), "fade"), q.flags.end()); parts.insert(parts.begin() + k, q); } }
        for (int t = 0; t < 40 && length() > want * 1.3; t++) { const int k = r.i((int)parts.size()); Part& p = parts[k]; const int half = fit(p.bars / 2, p.chords == "B"); if (half >= 4 && half < p.bars) p.bars = half; else if (parts.size() > 4 && k > 0 && k + 1 < (int)parts.size()) parts.erase(parts.begin() + k); }

        // and now everybody's part
        str o = "# " + src.folder + " | " + st.genre + " | " + title + "\n@ " + std::to_string((int)bpm) + " " + keyName(key) + fam.mode + src.opts; if (src.swing >= 0) o += " " + src.swingName + "=" + std::to_string(std::max(0, src.swing + r.i(9) - 4));
        o += "\n"; for (auto& b : band) o += "i " + b.name + " " + std::to_string(b.prog) + b.opts + "\n"; o += "c A " + prog[0].text + "\nc B " + prog[1].text + "\n" + extra; std::set<str> wantB, wantA; for (auto& p : parts) for (auto& n : p.pats) (p.chords == "B" ? wantB : wantA).insert(n);
        size_t busiest = 0; for (auto& q : src.pats) if (q.kind == 'd') busiest = std::max(busiest, q.drums.size()); str spice; if (drums && !st.pure && per == 16 && beat == 4 && r.p(.4)) spice = r.of(Vec<str>{ "sh=xoxoxoxoxoxoxoxo", "tb=....x.......x...", "tb=x.x.x.x.x.x.x.x.", "co=x..x..x...x.x...", "cb=x...x...x...x...", "rm=...x..x....x....", "cv=x..x..x...x.x...", "sh=o.x.o.x.o.x.o.x." });
        for (auto& q : src.pats) {
            const bool a = wantA.count(q.name) > 0, b = wantB.count(q.name) > 0; if (!a && !b) continue; int prog_ = 0; for (auto& i : band) if (i.name == q.inst) prog_ = i.prog;
            if (q.kind == 'd') { str back; for (auto& d : q.drums) if (any(d.first, "sn cl se")) { back = d.second; break; } o += "d " + q.name; std::set<str> used; for (auto& d : q.drums) { const auto n = drum(d.first, d.second, back); used.insert(n.first); o += " " + n.first + "=" + n.second; } if (!spice.empty() && q.drums.size() == busiest && !used.count(spice.substr(0, 2))) o += " " + spice; o += "\n"; continue; }
            if (q.kind == 'm') { if (a) o += "m " + q.name + " " + q.inst + " " + tune(q, 0) + "\n"; if (b) o += "m " + q.name + "_B " + q.inst + " " + tune(q, 1) + "\n"; continue; }
            o += str(1, q.kind) + " " + q.name + " " + q.inst + " " + (q.kind == 'b' ? bass(q, prog_) : q.kind == 'h' ? hits(q) : arp(q)) + "\n";
        }
        for (auto& p : parts) { o += "s " + std::to_string(p.bars) + " " + p.chords; for (auto& n : p.pats) { const Pattern* q = src.find(n); o += " " + n + (q && q->kind == 'm' && p.chords == "B" ? "_B" : ""); } for (auto& f : p.flags) o += " " + f; if (p.up) o += (p.up > 0 ? " +" : " ") + std::to_string(p.up); o += "\n"; }
        return o;
    }
};

// One song. text: how it is written. Tries until nothing in it is wrong and no long note hurts
inline DemoSong make(const Source& src, const Style& st, const Pool& pool, int nth, str& text, int* tries = nullptr) {
    DemoSong best; int least = 1 << 30; const str& title = st.titles[(size_t)nth - 1];
    for (int k = 0; k < 60; k++) {
        const str t = Composer(src, st, pool, title, k).write(title, nth, k); SongText s; s.read(t); if (s.songs.size() != 1) continue; DemoSong& d = s.songs[0]; if (tries) *tries = k + 1;
        int bad = (int)d.wrong.size() * 1000; if (!d.file.empty()) { const Song g = readMidi(d.file.data(), d.file.size()); if (!g.ok || g.len < 58 || g.len > 190) bad += 100; if (d.harsh * 14 > d.held) bad += 1 + d.harsh; } else bad += 5000;
        if (bad < least) { least = bad; best = d; text = t; } if (!bad) break;
    }
    return best;
}
}
