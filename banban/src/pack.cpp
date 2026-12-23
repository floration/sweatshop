// pack.cpp - packs the tile sheets, one a chapter, into assets\tiles.bin. Not part of the game. build.bat runs it only when that file is missing.
// File: THEMES sizes of 4 bytes, then the packed sheets.
#include "assets.h"
void logf_(const char*, ...) {}
void fatal(const char* f, ...) { va_list a; va_start(a, f); vprintf(f, a); va_end(a); puts(""); exit(1); }

int main(int argc, char** argv) {
    if (argc != THEMES + 1) fatal("pack: expected %d sheets", THEMES); std::vector<u8> head, body;
    for (int t = 0; t < THEMES; t++) {
        FILE* f = fopen(argv[t + 1], "rb"); if (!f) fatal("pack: can't open %s", argv[t + 1]); std::vector<u8> d; u8 b[65536]; size_t n; while ((n = fread(b, 1, sizeof b, f)) > 0) d.insert(d.end(), b, b + n); fclose(f); int w = 0, h = 0; Blob q = { d.data(), d.size() }; std::vector<u8> px = readPng(q, w, h); if (w != 1024 || h != 512) fatal("pack: %s has the wrong size", argv[t + 1]);
        std::vector<u8> z = TileCoder::pack(px, w, h), back(px.size()); TileCoder::unpack(z.data(), z.size(), back.data(), w, h); if (back != px) fatal("pack: %s does not unpack to the same picture", argv[t + 1]); for (int i = 0; i < 4; i++) head.push_back((u8)(z.size() >> (i * 8))); body.insert(body.end(), z.begin(), z.end()); printf("%s: %d to %d bytes\n", argv[t + 1], (int)d.size(), (int)z.size());
    }
    FILE* f = fopen("assets/tiles.bin", "wb"); if (!f) fatal("pack: can't write"); fwrite(head.data(), 1, head.size(), f); fwrite(body.data(), 1, body.size(), f); fclose(f); return 0;
}
